#include "Vintage.h"
#include <algorithm>
#include <cmath>
namespace sg {
namespace { constexpr float kCut = 8000.0f, kHoldHz = 31250.0f, kSteps = 2048.0f; } // 12-bit = +-2048 steps
void Vintage::prepare(double s) {
  sr = s;
  for (int c = 0; c < 2; ++c) for (int k = 0; k < 2; ++k) { pre[c][k].prepare(sr); post[c][k].prepare(sr); }
  reset();
}
void Vintage::reset() {
  for (int c = 0; c < 2; ++c) { for (int k = 0; k < 2; ++k) { pre[c][k].reset(); post[c][k].reset(); } holdPhase[c] = 1.0; held[c] = 0; }
}
// Always runs so the filters stay warm; returns x untouched when amount is 0.
float Vintage::process(int ch, float x, float amount) {
  float y = pre[ch][1].lowpass(pre[ch][0].lowpass(x, kCut), kCut);
  holdPhase[ch] += kHoldHz / sr;
  if (holdPhase[ch] >= 1.0) {
    holdPhase[ch] -= std::floor(holdPhase[ch]);
    std::uniform_real_distribution<float> u(-0.5f, 0.5f);
    // Dither fades out below one quantisation step so true silence stays silent.
    const float dither = (u(rng) + u(rng)) / kSteps * std::min(1.0f, std::abs(y) * kSteps);
    held[ch] = std::round((y + dither) * kSteps) / kSteps;
  }
  y = std::tanh(1.5f * held[ch]) / 1.5f;
  y = post[ch][1].lowpass(post[ch][0].lowpass(y, kCut), kCut);
  if (amount <= 0.0f) return x;
  return x + amount * (y - x);
}
}
