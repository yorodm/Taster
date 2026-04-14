#include "Taster.h"
#include "IPlug_include_in_plug_src.h"
#include "SampleLoader.h"

#if IPLUG_EDITOR
#include "IControls.h"
#endif

Taster::Taster(const InstanceInfo& info)
: iplug::Plugin(info, MakeConfig(kNumParams, kNumPresets))
{
  GetParam(kParamGain)->InitDouble("Gain", 100., 0., 100.0, 0.01, "%");

#if IPLUG_EDITOR // http://bit.ly/2S64BDd
  mMakeGraphicsFunc = [&]() {
    return MakeGraphics(*this, PLUG_WIDTH, PLUG_HEIGHT, PLUG_FPS);
  };
  
  mLayoutFunc = [&](IGraphics* pGraphics) {
    const IRECT bounds = pGraphics->GetBounds();
    const IRECT innerBounds = bounds.GetPadded(-10.f);
    const IRECT sliderBounds = innerBounds.GetFromLeft(150).GetMidVPadded(100);
    const IRECT versionBounds = innerBounds.GetFromTRHC(300, 20);
    const IRECT titleBounds = innerBounds.GetCentredInside(200, 50);

    if (pGraphics->NControls()) {
      pGraphics->GetBackgroundControl()->SetTargetAndDrawRECTs(bounds);
      pGraphics->GetControlWithTag(kCtrlTagSlider)->SetTargetAndDrawRECTs(sliderBounds);
      pGraphics->GetControlWithTag(kCtrlTagTitle)->SetTargetAndDrawRECTs(titleBounds);
      pGraphics->GetControlWithTag(kCtrlTagVersionNumber)->SetTargetAndDrawRECTs(versionBounds);
      return;
    }

    pGraphics->SetLayoutOnResize(true);
    pGraphics->AttachCornerResizer(EUIResizerMode::Size, true);
    pGraphics->LoadFont("Roboto-Regular", ROBOTO_FN);
    pGraphics->AttachPanelBackground(COLOR_DARK_GRAY);
    pGraphics->AttachControl(new IVSliderControl(sliderBounds, kParamGain), kCtrlTagSlider);
    
    // Title / Logo
    pGraphics->AttachControl(new ITextControl(titleBounds, "Taster", IText(40, COLOR_WHITE)), kCtrlTagTitle);
    
    // Load Button
    pGraphics->AttachControl(new IVButtonControl(titleBounds.GetVShifted(60), [this](IControl* pCaller) {
      WDL_String path;
      WDL_String dir;
      GetUI()->PromptForFile(path, dir, EFileAction::Open, "wav aif aiff");
      if (path.GetLength()) {
        this->LoadSample(path.Get());
      }
    }, "Load Sample"));

    // Waveform
    pGraphics->AttachControl(new taster::WaveControl(innerBounds.GetFromBottom(150)), kCtrlTagWaveform);

    WDL_String buildInfoStr;
    GetBuildInfoStr(buildInfoStr, __DATE__, __TIME__);
    pGraphics->AttachControl(new ITextControl(versionBounds, buildInfoStr.Get(), DEFAULT_TEXT.WithAlign(EAlign::Far).WithFGColor(COLOR_WHITE)), kCtrlTagVersionNumber);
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

  // Check for new sample from background
  if (mNewSampleReady.exchange(false)) {
    mActiveSample = mSampleData;
  }

  while (!mMidiQueue.Empty()) {
    IMidiMsg msg = mMidiQueue.Peek();
    if (msg.mOffset >= nFrames) break;

    if (msg.StatusMsg() == IMidiMsg::kNoteOn) {
      mPlayhead = 0.0;
      mVelocity = (float)msg.Velocity() / 127.f;
    } else if (msg.StatusMsg() == IMidiMsg::kNoteOff) {
      // For now, let's keep playing until the end of the sample (one-shot)
      // or we could stop it: mPlayhead = -1.0;
    }

    mMidiQueue.Remove();
  }
  
  for (int s = 0; s < nFrames; s++) {
    float left = 0.f;
    float right = 0.f;

    if (mActiveSample && mPlayhead >= 0.0) {
      long idx = (long)mPlayhead;
      if (idx < mActiveSample->mNumFrames) {
        left = mActiveSample->mLeft[idx] * mVelocity;
        right = mActiveSample->mRight[idx] * mVelocity;
        mPlayhead += 1.0; // Simplistic playback, no resampling yet
      } else {
        mPlayhead = -1.0;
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
