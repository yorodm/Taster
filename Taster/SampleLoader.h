#pragma once

#include "SampleData.h"
#include <memory>

class SampleLoader {
public:
  /**
   * Loads a WAV or AIFF file into a SampleData object.
   * @param path Full path to the audio file.
   * @return A shared pointer to the loaded SampleData, or nullptr on failure.
   */
  static std::shared_ptr<SampleData> LoadSample(const std::string& path);
};
