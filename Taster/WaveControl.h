#pragma once

#include "IControl.h"
#include <vector>
#include <algorithm>

namespace taster {

using namespace iplug;
using namespace igraphics;

class WaveControl : public IControl {
public:
  WaveControl(const IRECT& bounds) : IControl(bounds) {
    SetWantsMidi(false);
  }

  void SetSampleData(const std::vector<float>& data) {
    mPeaks.clear();
    if (data.empty()) {
      SetDirty(false);
      return;
    }

    int width = (int)mRECT.W();
    if (width <= 0) return;

    mPeaks.resize(width, {0.f, 0.f});
    float samplesPerPixel = (float)data.size() / (float)width;

    for (int i = 0; i < width; ++i) {
      int start = (int)(i * samplesPerPixel);
      int end = (int)((i + 1) * samplesPerPixel);
      float min = 0.f;
      float max = 0.f;
      for (int s = start; s < end && s < data.size(); ++s) {
        min = std::min(min, data[s]);
        max = std::max(max, data[s]);
      }
      mPeaks[i] = {min, max};
    }
    mNewData = true;
    SetDirty(false);
  }

  void SetPlayhead(double pos) {
    mPlayhead = pos;
    SetDirty(false);
  }

  void Draw(IGraphics& g) override {
    g.FillRect(COLOR_BLACK, mRECT);
    
    if (mPeaks.empty()) {
      g.DrawText(IText(14, COLOR_WHITE), "No sample loaded", mRECT);
      return;
    }

    float midY = mRECT.MH();
    float halfH = mRECT.H() / 2.f;

    for (int i = 0; i < mPeaks.size(); ++i) {
      float x = mRECT.L + i;
      g.DrawLine(COLOR_ORANGE, x, midY + mPeaks[i].first * halfH, x, midY + mPeaks[i].second * halfH);
    }

    if (mPlayhead >= 0.0) {
      float px = mRECT.L + (float)(mPlayhead * mRECT.W());
      g.DrawLine(COLOR_WHITE, px, mRECT.T, px, mRECT.B, nullptr, 2.f);
    }
  }

private:
  struct Peak { float first, second; };
  std::vector<Peak> mPeaks;
  double mPlayhead = -1.0;
  bool mNewData = false;
};

} // namespace taster
