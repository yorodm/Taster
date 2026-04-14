#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"
#include "SampleLoader.h"
#include <iostream>

std::shared_ptr<SampleData> SampleLoader::LoadSample(const std::string& path) {
  drwav wav;
  if (!drwav_init_file(&wav, path.c_str(), nullptr)) {
    std::cerr << "Failed to open file: " << path << std::endl;
    return nullptr;
  }

  auto data = std::make_shared<SampleData>();
  data->mNumFrames = wav.totalPCMFrameCount;
  data->mNumChannels = wav.channels;
  data->mSampleRate = wav.sampleRate;
  data->mFileName = path.substr(path.find_last_of("/\\") + 1);

  // Read interleaved samples
  std::vector<float> interleaved(data->mNumFrames * data->mNumChannels);
  drwav_read_pcm_frames_f32(&wav, data->mNumFrames, interleaved.data());

  // Deinterleave
  data->mLeft.resize(data->mNumFrames);
  data->mRight.resize(data->mNumFrames);

  if (data->mNumChannels == 1) {
    for (long i = 0; i < data->mNumFrames; ++i) {
      data->mLeft[i] = interleaved[i];
      data->mRight[i] = interleaved[i];
    }
  } else if (data->mNumChannels >= 2) {
    for (long i = 0; i < data->mNumFrames; ++i) {
      data->mLeft[i] = interleaved[i * data->mNumChannels];
      data->mRight[i] = interleaved[i * data->mNumChannels + 1];
    }
  }

  drwav_uninit(&wav);
  return data;
}
