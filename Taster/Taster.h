#pragma once

#include "IPlug_include_in_plug_hdr.h"
#include "IPlugMidi.h"
#include "SampleData.h"
#include "WaveControl.h"
#include <memory>
#include <atomic>

const int kNumPresets = 1;

enum EParams
{
  //Gain. Knob with optional text entry
  kParamGain = 0,
  // Attack. Knob with optional text entry
  kParamAttack,
  // Decay.  Knob with optional text entry
  kParamDecay,
  // Sustain.  Knob with optional text entry
  kParamSustain,
  // Release.  Knob with optional text entry
  kParamRelease,
  // MIDI note. Text entry
  kMidiNote,
  // Minimum velocity. Text entry
  kMinVelocity,
  // Maximun velocity. Text entry
  kMaxVelocity,
  // Obey note off. Checkbox
  kObeyNoteOff,
  kNumParams
};

enum ECtrlTags
{
  kCtrlTagVersionNumber = 0,
  kCtrlTagSlider,
  kCtrlTagTitle,
  kCtrlTagWaveform,
  kCtrlTagLoadBtn,
  kCtrlTagGain,
  kCtrlTagAttack,
  kCtrlTagDecay,
  kCtrlTagSustain,
  kCtrlTagRelease,
  kCtrlTagMidiNote,
  kCtrlTagMinVel,
  kCtrlTagMaxVel,
  kCtrlTagObeyNoteOff,
  kCtrlTagRowCount
};

using namespace iplug;
using namespace igraphics;

class Taster final : public Plugin
{
public:
  Taster(const InstanceInfo& info);

#if IPLUG_EDITOR
  bool OnHostRequestingSupportedViewConfiguration(int width, int height) override { return true; }
#endif

#if IPLUG_DSP // http://bit.ly/2S64BDd
  void ProcessBlock(sample** inputs, sample** outputs, int nFrames) override;
  void OnReset() override;
  void ProcessMidiMsg(const IMidiMsg& msg) override;
#endif

  void OnIdle() override;
  void LoadSample(const std::string& path);

private:
  std::shared_ptr<SampleData> mSampleData;
  std::shared_ptr<SampleData> mActiveSample; // Real-time safe copy
  std::atomic<bool> mNewSampleReady{false};

  IMidiQueue mMidiQueue;
  double mPlayhead = -1.0;
  float mVelocity = 0.f;
  std::shared_ptr<SampleData> mLastUISample;
  
  // Envelope State
  enum EEnvStage { kIdle, kAttack, kDecay, kSustain, kRelease };
  EEnvStage mEnvStage = kIdle;
  double mEnvValue = 0.0;
  double mEnvStep = 0.0;
};
