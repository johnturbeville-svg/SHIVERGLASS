#pragma once
#include <cmath>
namespace sg {
// One-pole parameter smoother; reaches ~99% of a step in about 'ms' * 1.0 (time constant ms/4.6).
struct Smoother {
  void reset(float sampleRate, float ms, float value) {
    coeff = std::exp(-4.6f / (0.001f * ms * sampleRate));
    current = target = value;
  }
  void setTarget(float t) { target = t; }
  void snap(float v) { current = target = v; }
  float next() { current = target + (current - target) * coeff; return current; }
  float value() const { return current; }
  float target = 0, current = 0, coeff = 0;
};
}
