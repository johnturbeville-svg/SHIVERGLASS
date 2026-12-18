#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
#include <numbers>

namespace sgt {
inline std::vector<float> sine(float hz, float sr, int n, float amp = 0.5f) {
  std::vector<float> v(n);
  for (int i = 0; i < n; ++i) v[i] = amp * std::sin(2.0f * std::numbers::pi_v<float> * hz * i / sr);
  return v;
}
inline std::vector<float> impulse(int n, int at = 0) { std::vector<float> v(n, 0.0f); if (at < n) v[at] = 1.0f; return v; }
inline std::vector<float> silence(int n) { return std::vector<float>(n, 0.0f); }
inline std::vector<float> slice(const std::vector<float>& v, int from, int to) { return {v.begin() + from, v.begin() + to}; }
// Frequency via upward zero crossings with linear interpolation.
inline float measureFreq(const std::vector<float>& v, float sr) {
  double first = -1, last = -1; int count = 0;
  for (size_t i = 1; i < v.size(); ++i) {
    if (v[i - 1] < 0.0f && v[i] >= 0.0f) {
      double t = (i - 1) + v[i - 1] / (v[i - 1] - v[i]);
      if (first < 0) first = t; else ++count;
      last = t;
    }
  }
  return count > 0 ? float(count * sr / (last - first)) : 0.0f;
}
// Dominant frequency: Goertzel power scan on a Hann-windowed signal, coarse then fine.
inline float goertzelPower(const std::vector<float>& v, float hz, float sr) {
  const double w = 2.0 * std::numbers::pi * hz / sr, c = 2.0 * std::cos(w);
  double s1 = 0, s2 = 0; const size_t n = v.size();
  for (size_t i = 0; i < n; ++i) {
    const double win = 0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * i / (n - 1));
    const double s0 = v[i] * win + c * s1 - s2; s2 = s1; s1 = s0;
  }
  return float(s1 * s1 + s2 * s2 - c * s1 * s2);
}
inline float dominantFreq(const std::vector<float>& v, float sr, float lo = 20.0f, float hi = 5000.0f) {
  float best = lo, bp = -1;
  for (float f = lo; f <= hi; f += 2.0f) { float p = goertzelPower(v, f, sr); if (p > bp) { bp = p; best = f; } }
  const float c = best; bp = -1;
  for (float f = c - 2.0f; f <= c + 2.0f; f += 0.05f) { float p = goertzelPower(v, f, sr); if (p > bp) { bp = p; best = f; } }
  return best;
}
inline float maxJump(const std::vector<float>& v) {
  float m = 0; for (size_t i = 1; i < v.size(); ++i) m = std::max(m, std::abs(v[i] - v[i - 1])); return m;
}
inline float rms(const std::vector<float>& v) {
  double s = 0; for (float x : v) s += double(x) * x; return v.empty() ? 0.0f : float(std::sqrt(s / v.size()));
}
inline float peak(const std::vector<float>& v) { float m = 0; for (float x : v) m = std::max(m, std::abs(x)); return m; }
inline bool hasNaN(const std::vector<float>& v) { for (float x : v) if (!std::isfinite(x)) return true; return false; }
inline float db(float lin) { return 20.0f * std::log10(std::max(lin, 1e-12f)); }
}
#include <random>
namespace sgt {
inline std::vector<float> noise(int n, float amp = 0.5f, unsigned seed = 7) {
  std::mt19937 g(seed); std::uniform_real_distribution<float> u(-amp, amp);
  std::vector<float> v(n); for (auto& x : v) x = u(g); return v;
}
inline int argPeak(const std::vector<float>& v, int from, int to) {
  int b = from; for (int i = from; i < to; ++i) if (std::abs(v[i]) > std::abs(v[b])) b = i; return b;
}
inline float bandPower(const std::vector<float>& v, float sr, std::initializer_list<float> freqs) {
  double s = 0; for (float f : freqs) s += goertzelPower(v, f, sr); return float(s / freqs.size());
}
}
