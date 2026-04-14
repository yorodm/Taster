#include "Taster.h"
#include "IPlug_include_in_plug_src.h"
#include "SampleLoader.h"
#include <IGraphicsStructs.h>

#if IPLUG_EDITOR
#include "IControls.h"
#include "RectSplitter.h"
#endif

Taster::Taster(const InstanceInfo& info)
: iplug::Plugin(info, MakeConfig(kNumParams, kNumPresets))
{
  GetParam(kParamGain)->InitDouble("Gain", 100., 0., 100.0, 0.01, "%");
  GetParam(kParamAttack)->InitDouble("Attack", 10., 1., 1000.0, 0.1, "ms");
  GetParam(kParamDecay)->InitDouble("Decay", 10., 1., 1000.0, 0.1, "ms");
  GetParam(kParamSustain)->InitDouble("Sustain", 100., 0., 100.0, 0.1, "%");
  GetParam(kParamRelease)->InitDouble("Release", 10., 1., 1000.0, 0.1, "ms");
  GetParam(kMidiNote)->InitInt("MIDI Note", 60, 0, 127);
  GetParam(kMinVelocity)->InitInt("Min Velocity", 0, 0, 127);
  GetParam(kMaxVelocity)->InitInt("Max Velocity", 127, 0, 127);
  GetParam(kObeyNoteOff)->InitBool("Obey Note Off", true);

#if IPLUG_EDITOR // http://bit.ly/2S64BDd
  mMakeGraphicsFunc = [&]() {
    return MakeGraphics(*this, PLUG_WIDTH, PLUG_HEIGHT, PLUG_FPS);
  };

  mLayoutFunc = [&](IGraphics* pGraphics) {
    const IRECT bounds = pGraphics->GetBounds();

    // Base design dimensions
    const float kBaseWidth = 1024.f;
    const float kBaseHeight = 768.f;

    // Calculate scaling factors
    const float scaleX = bounds.W() / kBaseWidth;
    const float scaleY = bounds.H() / kBaseHeight;
    const float scale = std::min(scaleX, scaleY);

    // Minimum constraints for functional areas
    const float kMinTopH = 180.f;
    const float kMinBottomH = 150.f;
    const float kMinWaveformW = 200.f;
    const float kMinLoadAreaW = 200.f;

    // Scaled padding (tight, maximize knob widget size)
    const float scaledPadding = 0.f;
    const float scaledSmallPadding = -3.f * scale;

    // Calculate zone heights proportionally with minimums
    // 70% top section (waveform + load), 30% bottom section (knobs)
    float topH = std::max(kMinTopH, bounds.H() * 0.7f);
    float bottomH = bounds.H() - topH;

    // Ensure bottom area doesn't go below minimum
    if (bottomH < kMinBottomH) {
      bottomH = kMinBottomH;
      topH = bounds.H() - bottomH;
    }

    // Convert pixel heights to fractions for RectSplitter
    // NOTE: TakeTop/TakeBottom apply fractions to the CURRENT remaining area,
    // not the original bounds. So we must convert against the remaining size.
    float topFrac = topH / bounds.H();

    RectSplitter splitter(bounds);
    IRECT topArea = splitter.TakeTop(topFrac);
    IRECT bottomArea = splitter.TakeRemaining();  // All that's left after top

    RectSplitter topSplitter(topArea);
    float waveFrac = 0.6f;
    IRECT waveControlArea = topSplitter.TakeLeft(waveFrac).GetPadded(scaledPadding);
    IRECT loadControlArea = topSplitter.TakeRemaining().GetPadded(scaledPadding);

    // Ensure minimum widths (recalculate with fractions)
    if (waveControlArea.W() < kMinWaveformW) {
      topSplitter = RectSplitter(topArea);
      waveFrac = kMinWaveformW / topArea.W();
      waveControlArea = topSplitter.TakeLeft(waveFrac).GetPadded(scaledPadding);
      loadControlArea = topSplitter.TakeRemaining().GetPadded(scaledPadding);
    }

    if (loadControlArea.W() < kMinLoadAreaW) {
      topSplitter = RectSplitter(topArea);
      waveFrac = 1.0f - (kMinLoadAreaW / topArea.W());
      waveControlArea = topSplitter.TakeLeft(waveFrac).GetPadded(scaledPadding);
      loadControlArea = topSplitter.TakeRemaining().GetPadded(scaledPadding);
    }

    // Knob area — use full bottom area with minimal padding
    IRECT gridArea = bottomArea.GetPadded(scaledPadding);

    // Scaled font sizes
    const float titleFontSize = 40.f * scale;
    const float versionFontSize = 12.f * scale;

    // IVStyle for knobs — labels visible, values editable
    const IVStyle style = IVStyle()
      // Layout / visibility
      .WithDrawFrame(false)
      .WithDrawShadows(false)
      .WithShowLabel(true)        // Show parameter name
      .WithShowValue(true)        // Show current value
      // Colors (Ableton-inspired)
      .WithColor(EVColor::kBG, COLOR_TRANSPARENT)                 // no widget bg fill
      .WithColor(EVColor::kFG, IColor(255, 190, 190, 190))  // indicator
      .WithColor(EVColor::kPR, IColor(255, 0, 140, 255))    // active arc (blue)
      .WithColor(EVColor::kFR, IColor(255, 60, 60, 60))     // frame
      .WithColor(EVColor::kX1, COLOR_WHITE)                  // label text
      .WithColor(EVColor::kX2, COLOR_WHITE)                  // value text
      // Shape / sizing
      .WithRoundness(1.0f)       // circular knob
      .WithFrameThickness(0.5f)  // thin outer frame
      .WithWidgetFrac(0.95f);    // knob fills 95% of cell (maximum size)

    // Helper to create knobs with the shared style
    // Constructor: IVKnobControl(bounds, paramIdx, label, style, valueIsEditable, valueInWidget, a1, a2, aAnchor, direction, gearing, trackSize)
    auto makeKnob = [&](const IRECT& cell, int paramIdx, ECtrlTags tag) {
      pGraphics->AttachControl(new IVKnobControl(cell, paramIdx, "", style,
        true  /*valueIsEditable*/,
        false /*valueInWidget*/,
        -135.f, 135.f, -135.f,  // 270° arc
        EDirection::Vertical, DEFAULT_GEARING, 2.f), tag);
    };

    // Helper to create toggles
    auto makeToggle = [&](const IRECT& cell, int paramIdx, ECtrlTags tag) {
      pGraphics->AttachControl(new IVToggleControl(cell, paramIdx, "", style), tag);
    };

    // Resize handler — update all existing controls
    if (pGraphics->NControls()) {
      pGraphics->GetBackgroundControl()->SetTargetAndDrawRECTs(bounds);
      pGraphics->GetControlWithTag(kCtrlTagWaveform)->SetTargetAndDrawRECTs(waveControlArea);

      // Load area controls
      IRECT titleBounds = loadControlArea.GetFromTop(loadControlArea.H() * 0.4f);
      IRECT loadBtnBounds = loadControlArea.GetFromTop(loadControlArea.H() * 0.7f).GetReducedFromTop(loadControlArea.H() * 0.4f).GetPadded(scaledSmallPadding);
      IRECT versionBounds = loadControlArea.GetFromBottom(loadControlArea.H() * 0.3f).GetPadded(scaledSmallPadding);

      pGraphics->GetControlWithTag(kCtrlTagTitle)->SetTargetAndDrawRECTs(titleBounds);
      pGraphics->GetControlWithTag(kCtrlTagLoadBtn)->SetTargetAndDrawRECTs(loadBtnBounds);
      pGraphics->GetControlWithTag(kCtrlTagVersionNumber)->SetTargetAndDrawRECTs(versionBounds);

      // Bottom grid
      RectSplitter bottomSplitter(gridArea);
      IRECT row1 = bottomSplitter.TakeTop(0.5f);
      IRECT row2 = bottomSplitter.TakeRemaining();

      // Row 1 knobs (5 columns)
      const int row1Cols = 5;
      for (int i = 0; i < row1Cols; ++i) {
        IRECT cell = row1.GetGridCell(i, 1, row1Cols).GetPadded(scaledPadding);
        ECtrlTags tag = (ECtrlTags)(kCtrlTagGain + i);
        pGraphics->GetControlWithTag(tag)->SetTargetAndDrawRECTs(cell);
      }

      // Row 2 controls (4 columns)
      const int row2Cols = 4;
      for (int i = 0; i < row2Cols; ++i) {
        IRECT cell = row2.GetGridCell(i, 1, row1Cols).GetPadded(scaledPadding);
        ECtrlTags tag = (ECtrlTags)(kCtrlTagMidiNote + i);
        pGraphics->GetControlWithTag(tag)->SetTargetAndDrawRECTs(cell);
      }

      return;
    }

    // Initial setup
    pGraphics->SetLayoutOnResize(true);
    pGraphics->AttachCornerResizer(EUIResizerMode::Size, true);
    pGraphics->LoadFont("Roboto-Regular", ROBOTO_FN);
    pGraphics->AttachPanelBackground(COLOR_DARK_GRAY);

    // Waveform
    pGraphics->AttachControl(new taster::WaveControl(waveControlArea), kCtrlTagWaveform);

    // Load Area
    IRECT titleBounds = loadControlArea.GetFromTop(loadControlArea.H() * 0.4f);
    IRECT loadBtnBounds = loadControlArea.GetFromTop(loadControlArea.H() * 0.7f).GetReducedFromTop(loadControlArea.H() * 0.4f).GetPadded(scaledSmallPadding);
    IRECT versionBounds = loadControlArea.GetFromBottom(loadControlArea.H() * 0.3f).GetPadded(scaledSmallPadding);

    pGraphics->AttachControl(new ITextControl(titleBounds, "Taster", IText(titleFontSize, COLOR_WHITE)), kCtrlTagTitle);

    pGraphics->AttachControl(new IVButtonControl(loadBtnBounds, [this](IControl* pCaller) {
      WDL_String path;
      WDL_String dir;
      GetUI()->PromptForFile(path, dir, EFileAction::Open, "wav aif aiff");
      if (path.GetLength()) {
        this->LoadSample(path.Get());
      }
    }, "Load Sample"), kCtrlTagLoadBtn);

    WDL_String buildInfoStr;
    GetBuildInfoStr(buildInfoStr, __DATE__, __TIME__);
    pGraphics->AttachControl(new ITextControl(versionBounds, buildInfoStr.Get(), IText(versionFontSize, COLOR_WHITE).WithAlign(EAlign::Far)), kCtrlTagVersionNumber);

    // Knobs Grid
    RectSplitter bottomSplitter(gridArea);
    IRECT row1 = bottomSplitter.TakeTop(0.5f);
    IRECT row2 = bottomSplitter.TakeRemaining();

    // Row 1 (5 columns): Gain, Attack, Decay, Sustain, Release
    const int row1Cols = 5;
    const int row1Params[] = {kParamGain, kParamAttack, kParamDecay, kParamSustain, kParamRelease};
    const ECtrlTags row1Tags[] = {kCtrlTagGain, kCtrlTagAttack, kCtrlTagDecay, kCtrlTagSustain, kCtrlTagRelease};

    for (int i = 0; i < row1Cols; ++i) {
      IRECT cell = row1.GetGridCell(i, 1, row1Cols).GetPadded(scaledPadding);
      makeKnob(cell, row1Params[i], row1Tags[i]);
    }

    // Row 2 (4 columns): MIDI Note, Min Vel, Max Vel, Obey Note Off
    const int row2Cols = 4;
    const int row2Params[] = {kMidiNote, kMinVelocity, kMaxVelocity, kObeyNoteOff};
    const ECtrlTags row2Tags[] = {kCtrlTagMidiNote, kCtrlTagMinVel, kCtrlTagMaxVel, kCtrlTagObeyNoteOff};

    for (int i = 0; i < row2Cols; ++i) {
      IRECT cell = row2.GetGridCell(i, 1, row1Cols).GetPadded(scaledPadding);
      if (i == 3) {
        makeToggle(cell, row2Params[i], row2Tags[i]);
      } else {
        makeKnob(cell, row2Params[i], row2Tags[i]);
      }
    }
  };
#endif
}

#include <thread>

void Taster::LoadSample(const std::string& path) {
  std::thread([this, path]() {
    auto loadedData = SampleLoader::LoadSample(path);
    if (loadedData) {
      loadedData->Resample(GetSampleRate());
      mSampleData = loadedData;
      mNewSampleReady = true;

      // Update UI from main thread if needed, but for now we'll do it in OnIdle or similar
      // or just use the atomic flag to trigger update.
    }
  }).detach();
}

void Taster::OnIdle() {
  if (GetUI()) {
    // Check for new sample to update waveform
    if (mActiveSample != mLastUISample) {
      if (mActiveSample) {
        GetUI()->GetControlWithTag(kCtrlTagWaveform)->As<taster::WaveControl>()->SetSampleData(mActiveSample->mLeft);
      }
      mLastUISample = mActiveSample;
    }

    if (mActiveSample && mPlayhead >= 0.0) {
      GetUI()->GetControlWithTag(kCtrlTagWaveform)->As<taster::WaveControl>()->SetPlayhead(mPlayhead / (double)mActiveSample->mNumFrames);
    } else {
      GetUI()->GetControlWithTag(kCtrlTagWaveform)->As<taster::WaveControl>()->SetPlayhead(-1.0);
    }
  }
}

#if IPLUG_DSP
void Taster::OnReset() {
  mMidiQueue.Resize(GetBlockSize());
}

void Taster::ProcessMidiMsg(const IMidiMsg& msg) {
  mMidiQueue.Add(msg);
}

void Taster::ProcessBlock(sample** inputs, sample** outputs, int nFrames)
{
  const int nChans = NOutChansConnected();
  const double gain = GetParam(kParamGain)->Value() / 100.;
  const double attack = GetParam(kParamAttack)->Value() * 0.001 * GetSampleRate();
  const double decay = GetParam(kParamDecay)->Value() * 0.001 * GetSampleRate();
  const double sustain = GetParam(kParamSustain)->Value() / 100.;
  const double release = GetParam(kParamRelease)->Value() * 0.001 * GetSampleRate();
  const int targetNote = GetParam(kMidiNote)->Value();
  const int minVel = GetParam(kMinVelocity)->Value();
  const int maxVel = GetParam(kMaxVelocity)->Value();
  const bool obeyNoteOff = GetParam(kObeyNoteOff)->Bool();

  // Check for new sample from background
  if (mNewSampleReady.exchange(false)) {
    mActiveSample = mSampleData;
  }

  while (!mMidiQueue.Empty()) {
    IMidiMsg msg = mMidiQueue.Peek();
    if (msg.mOffset >= nFrames) break;

    if (msg.StatusMsg() == IMidiMsg::kNoteOn) {
      if (msg.NoteNumber() == targetNote && msg.Velocity() >= minVel && msg.Velocity() <= maxVel) {
        mPlayhead = 0.0;
        mVelocity = (float)msg.Velocity() / 127.f;
        mEnvStage = kAttack;
        mEnvStep = 1.0 / std::max(1.0, attack);
      }
    } else if (msg.StatusMsg() == IMidiMsg::kNoteOff) {
      if (msg.NoteNumber() == targetNote && obeyNoteOff) {
        if (mEnvStage != kIdle) {
          mEnvStage = kRelease;
          mEnvStep = -mEnvValue / std::max(1.0, release);
        }
      }
    }

    mMidiQueue.Remove();
  }

  for (int s = 0; s < nFrames; s++) {
    // Process Envelope
    switch (mEnvStage) {
      case kAttack:
        mEnvValue += mEnvStep;
        if (mEnvValue >= 1.0) {
          mEnvValue = 1.0;
          mEnvStage = kDecay;
          mEnvStep = (sustain - 1.0) / std::max(1.0, decay);
        }
        break;
      case kDecay:
        mEnvValue += mEnvStep;
        if (mEnvStep < 0 && mEnvValue <= sustain) {
          mEnvValue = sustain;
          mEnvStage = kSustain;
          mEnvStep = 0.0;
        } else if (mEnvStep >= 0 && mEnvValue >= sustain) {
           mEnvValue = sustain;
           mEnvStage = kSustain;
          mEnvStep = 0.0;
        }
        break;
      case kSustain:
        break;
      case kRelease:
        mEnvValue += mEnvStep;
        if (mEnvValue <= 0.0) {
          mEnvValue = 0.0;
          mEnvStage = kIdle;
          mPlayhead = -1.0;
        }
        break;
      case kIdle:
        mEnvValue = 0.0;
        break;
    }

    float left = 0.f;
    float right = 0.f;

    if (mActiveSample && mPlayhead >= 0.0) {
      long idx = (long)mPlayhead;
      if (idx < mActiveSample->mNumFrames) {
        float amp = (float)(mEnvValue * mVelocity);
        left = mActiveSample->mLeft[idx] * amp;
        right = mActiveSample->mRight[idx] * amp;
        mPlayhead += 1.0;
      } else {
        // If not obeying note off, we stay in release or just end
        if (mEnvStage != kRelease) {
           mEnvStage = kRelease;
           mEnvStep = -mEnvValue / std::max(1.0, release);
        }
        if (mEnvValue <= 0.0) {
           mPlayhead = -1.0;
        }
      }
    }

    outputs[0][s] = left * gain;
    if (nChans > 1) {
      outputs[1][s] = right * gain;
    }
  }

  mMidiQueue.Flush(nFrames);
}
#endif
