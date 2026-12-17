#pragma once
#include <cstdint>
#include <random>
#include <vector>
namespace sg {
// At each splice boundary, with the given probability, records the next S/n samples (n in {2,3,4,6,8})
// and plays that fragment n times in total, with 2 ms fades at every switch. Channel 0 makes the
// decision; channel 1 must be processed on the same sample and follows it.
class Stutter {
public:
  void prepare(double sampleRate, int maxSamples);
  void reset();
  void setSeed(uint32_t seed);
  float process(int ch, float x, float spliceSamples, float probability);
private:
  struct Chan { std::vector<float> frag; int pos = 0, periodLen = 0, n = 0, F = 0; bool prevStutter = false; };
  Chan chans[2];
  std::mt19937 rng{1};
  int fade = 96, decidedN = 0;
};
}
