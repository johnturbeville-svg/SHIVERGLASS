#pragma once
#include <random>
#include "Svf.h"
namespace sg {
// Lo-fi grit: 8 kHz 4-pole low-pass, sample-and-hold to 31.25 kHz, 12-bit quantise with TPDF dither,
// soft saturation, then another 8 kHz 4-pole low-pass. 'amount' (0..1) crossfades clean -> vintage.
class Vintage {
public:
  void prepare(double sampleRate);
  void reset();
  float process(int ch, float x, float amount);
private:
  Svf pre[2][2], post[2][2];
  double sr = 48000, holdPhase[2] = {0, 0}; float held[2] = {0, 0};
  std::mt19937 rng{11};
};
}
