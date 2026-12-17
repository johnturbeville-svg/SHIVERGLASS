#pragma once
#include <vector>
namespace sg {
class DelayLine {
public:
  void allocate(int channels, int maxSamples);
  void clear();
  // Writes x, returns the signal delaySamples ago (0 = x itself). Linear interpolation.
  float process(int ch, float x, float delaySamples);
private:
  std::vector<std::vector<float>> data; std::vector<int> pos; int n = 0;
};
}
