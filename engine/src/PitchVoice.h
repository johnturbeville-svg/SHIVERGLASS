#pragma once
#include "RingBuffer.h"
namespace sg {
class PitchVoice {
public:
  void prepare(double sampleRate);
  void reset();
  float process(const RingBuffer& rb, int ch, float spliceSamples, float semitones, bool reverse);
  // Extra buffer (samples) needed beyond the raw splice reach, for slice alignment.
  int alignReach() const { return maxSearch + maxWindow + 8; }
private:
  double ago(double p, double S, double r, bool reverse) const;
  double align(const RingBuffer& rb, int ch, double agoNew, double agoOther, double S) const;
  double phase = 0, lastSemis = 1e9, ratio = 1;
  double offset[2] = {0, 0};
  int maxSearch = 480, maxWindow = 480;
};
}
