#include "Svf.h"
#include <algorithm>
#include <cmath>
#include <numbers>
namespace sg {
static constexpr float kDamp = 1.41421356f; // 1/Q
void Svf::prepare(double sampleRate) { sr = sampleRate; reset(); }
void Svf::reset() { ic1 = ic2 = 0; lastHz = -1; }
void Svf::tick(float x, float hz, float& low, float& band) {
  if (hz != lastHz) {
    lastHz = hz;
    const float f = std::clamp(hz, 10.0f, float(sr * 0.49));
    const float g = std::tan(std::numbers::pi_v<float> * f / float(sr));
    a1 = 1.0f / (1.0f + g * (g + kDamp)); a2 = g * a1; a3 = g * a2;
  }
  const float v3 = x - ic2;
  const float v1 = a1 * ic1 + a2 * v3;
  const float v2 = ic2 + a2 * ic1 + a3 * v3;
  ic1 = 2.0f * v1 - ic1; ic2 = 2.0f * v2 - ic2;
  low = v2; band = v1;
}
float Svf::lowpass(float x, float hz) { float l, b; tick(x, hz, l, b); return l; }
float Svf::highpass(float x, float hz) { float l, b; tick(x, hz, l, b); return x - kDamp * b - l; }
}
