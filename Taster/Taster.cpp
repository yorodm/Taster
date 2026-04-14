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
    RectSplitter splitter(bounds);

    IRECT topArea = splitter.TakeTop(0.6f);
    RectSplitter topSplitter(topArea);

    IRECT bottomArea = splitter.TakeRemaining();
    IRECT waveControlArea = topSplitter.TakeLeft(0.6f).GetPadded(-10);
    IRECT loadControlArea = topSplitter.TakeRemaining().GetPadded(-10);

    // Grid for knobs: 2 rows, 4 columns
    IRECT gridArea = bottomArea.GetPadded(-10);

    if (pGraphics->NControls()) {
      pGraphics->GetBackgroundControl()->SetTargetAndDrawRECTs(bounds);
      pGraphics->GetControlWithTag(kCtrlTagWaveform)->SetTargetAndDrawRECTs(waveControlArea);
      // We would need to update others too if we used tags for everything
      return;
    }

    pGraphics->SetLayoutOnResize(true);
    pGraphics->AttachCornerResizer(EUIResizerMode::Size, true);
    pGraphics->LoadFont("Roboto-Regular", ROBOTO_FN);
    pGraphics->AttachPanelBackground(COLOR_DARK_GRAY);

    // Waveform
    pGraphics->AttachControl(new taster::WaveControl(waveControlArea), kCtrlTagWaveform);

    // Load Area
    RectSplitter loadSplitter(loadControlArea);
    IRECT titleBounds = loadSplitter.TakeTop(0.4f);
    IRECT loadBtnBounds = loadSplitter.TakeTop(0.4f).GetPadded(-5);
    IRECT versionBounds = loadSplitter.TakeRemaining().GetPadded(-5);

    pGraphics->AttachControl(new ITextControl(titleBounds, "Taster", IText(40, COLOR_WHITE)), kCtrlTagTitle);
    
    pGraphics->AttachControl(new IVButtonControl(loadBtnBounds, [this](IControl* pCaller) {
      WDL_String path;
      WDL_String dir;
      GetUI()->PromptForFile(path, dir, EFileAction::Open, "wav aif aiff");
      if (path.GetLength()) {
        this->LoadSample(path.Get());
      }
    }, "Load Sample"));

    WDL_String buildInfoStr;
    GetBuildInfoStr(buildInfoStr, __DATE__, __TIME__);
    pGraphics->AttachControl(new ITextControl(versionBounds, buildInfoStr.Get(), DEFAULT_TEXT.WithAlign(EAlign::Far).WithFGColor(COLOR_WHITE)), kCtrlTagVersionNumber);

    // Knobs Grid
    // Row 1: Gain, Attack, Decay, Sustain, Release (5 columns)
    // Row 2: MIDI Note, Min Vel, Max Vel, Obey Note Off (4 columns)

    RectSplitter bottomSplitter(gridArea);
    IRECT row1 = bottomSplitter.TakeTop(0.5f);
    IRECT row2 = bottomSplitter.TakeRemaining();

    // Row 1 (5 columns)
    for (int i = 0; i < 5; ++i) {
      IRECT cell = row1.GetGridCell(i, 1, 5).GetPadded(-5);
      int paramIdx = -1;
      switch(i) {
        case 0: paramIdx = kParamGain; break;
        case 1: paramIdx = kParamAttack; break;
        case 2: paramIdx = kParamDecay; break;
        case 3: paramIdx = kParamSustain; break;
        case 4: paramIdx = kParamRelease; break;
      }
      pGraphics->AttachControl(new IVKnobControl(cell, paramIdx));
    }

    // Row 2 (4 columns)
    for (int i = 0; i < 4; ++i) {
      IRECT cell = row2.GetGridCell(i, 1, 4).GetPadded(-5);
      switch(i) {
        case 0: pGraphics->AttachControl(new IVKnobControl(cell, kMidiNote)); break;
        case 1: pGraphics->AttachControl(new IVKnobControl(cell, kMinVelocity)); break;
        case 2: pGraphics->AttachControl(new IVKnobControl(cell, kMaxVelocity)); break;
        case 3: pGraphics->AttachControl(new IVToggleControl(cell, kObeyNoteOff)); break;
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
