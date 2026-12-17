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
