#pragma once
#include "RingBuffer.h"
namespace sg {
// Two read heads half a splice apart, crossfaded with sin^2 / cos^2. Each head's read position is
// integrated sample by sample (it moves by 1-r per sample forward, 1+r reversed), and direction is
// latched when the head starts a new slice, so changing Pitch, Splice or Reverse never jumps a head.
class PitchVoice {
public:
  void prepare(double sampleRate, double phaseOffset = 0.0);
  void reset();
  float process(const RingBuffer& rb, int ch, float spliceSamples, float semitones, bool reverse);
  // Number of buffer reads one alignment search makes for a splice of S samples.
  long alignCostPerCall(double S) const;
  // Extra buffer (samples) needed beyond the raw splice reach, for slice alignment.
  int alignReach() const { return maxSearch + maxWindow + 8; }
private:
  double align(const RingBuffer& rb, int ch, double agoNew, double agoOther, double S) const;
  void startSlice(int h, const RingBuffer& rb, int ch, double S, double r, bool reverse);
  double phase = 0, phaseOffset = 0, lastSemis = 1e9, ratio = 1;
  double agoH[2] = {1, 1};
  bool revH[2] = {false, false}, primed = false;
  int maxSearch = 480, maxWindow = 480, stride = 1;
};
}
