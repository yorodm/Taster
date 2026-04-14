#pragma once

#include <vector>
#include <string>

/**
 * @struct SampleData
 * @brief Holds deinterleaved stereo audio data and basic metadata.
 */
struct SampleData {
  std::vector<float> mLeft;
  std::vector<float> mRight;
  double mSampleRate = 0.0;
  int mNumChannels = 0;
  long mNumFrames = 0;
  std::string mFileName;

  bool IsValid() const {
    return mNumFrames > 0 && !mLeft.empty();
  }

  void Clear() {
    mLeft.clear();
    mRight.clear();
    mSampleRate = 0.0;
    mNumChannels = 0;
    mNumFrames = 0;
    mFileName = "";
  }

  void Resample(double targetSampleRate) {
    if (mSampleRate == targetSampleRate || mSampleRate <= 0 || targetSampleRate <= 0) return;
    
    long newFrames = (long)(mNumFrames * (targetSampleRate / mSampleRate));
    std::vector<float> newLeft(newFrames);
    std::vector<float> newRight(newFrames);

    for (long i = 0; i < newFrames; ++i) {
      double pos = i * (mSampleRate / targetSampleRate);
      long idx1 = (long)pos;
      long idx2 = std::min(idx1 + 1, mNumFrames - 1);
      float frac = (float)(pos - idx1);

      newLeft[i] = mLeft[idx1] * (1.f - frac) + mLeft[idx2] * frac;
      newRight[i] = mRight[idx1] * (1.f - frac) + mRight[idx2] * frac;
    }

    mLeft = std::move(newLeft);
    mRight = std::move(newRight);
    mNumFrames = newFrames;
    mSampleRate = targetSampleRate;
  }
};
