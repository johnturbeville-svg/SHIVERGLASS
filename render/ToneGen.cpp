#include "ToneGen.h"
#include <cmath>
#include <numbers>
#include <random>
#include <stdexcept>
namespace sg {
namespace {
constexpr double kPi = std::numbers::pi;
double midiHz(int n) { return 440.0 * std::pow(2.0, (n - 69) / 12.0); }

void pluck(Audio& a, unsigned sr) {
  const int notes[] = {52, 55, 59, 64, 62, 59, 57, 55}; // E minor-ish arpeggio
  std::mt19937 g(3); std::uniform_real_distribution<float> u(-1, 1);
  for (int k = 0; k < 8; ++k) {
    const int start = int(k * 0.5 * sr) + (k >= 4 ? int(2.0 * sr) : 0);
    const int len = int(sr / midiHz(notes[k]));
    std::vector<float> ks(len); for (auto& x : ks) x = 0.5f * u(g);
    float prev = 0;
    for (int i = 0; start + i < (int)a.left.size() && i < int(3.0 * sr); ++i) {
      const int j = i % len;
      const float y = 0.996f * 0.5f * (ks[j] + prev);
      prev = ks[j]; ks[j] = y;
      a.left[start + i] += 0.6f * y;
    }
  }
}
void chord(Audio& a, unsigned sr) {
  const int notes[] = {57, 60, 64};
  const int n = (int)a.left.size();
  for (int note : notes) {
    const double f = midiHz(note); double ph = 0;
    for (int i = 0; i < n; ++i) {
      const double t = double(i) / sr;
      const double env = std::min(1.0, t / 0.3) * (t < 5.0 ? 1.0 : std::max(0.0, 1.0 - (t - 5.0) / 1.0));
      ph += f / sr; ph -= std::floor(ph);
      a.left[i] += float(0.12 * env * (2.0 * ph - 1.0));
    }
  }
}
void drums(Audio& a, unsigned sr) {
  std::mt19937 g(5); std::uniform_real_distribution<float> u(-1, 1);
  const int beat = sr / 2; // 120 BPM
  const int n = (int)a.left.size();
  for (int b = 0; b * beat < n; ++b) {
    for (int half = 0; half < 2; ++half) { // hats on 8ths
      const int s = b * beat + half * beat / 2;
      for (int i = 0; i < int(0.05 * sr) && s + i < n; ++i) a.left[s + i] += 0.12f * u(g) * std::exp(-float(i) / (0.01f * sr));
    }
    const int s = b * beat;
    if (b % 2 == 0) { // kick
      double ph = 0;
      for (int i = 0; i < int(0.3 * sr) && s + i < n; ++i) {
        const double t = double(i) / sr; ph += (50.0 + 100.0 * std::exp(-t * 30.0)) / sr;
        a.left[s + i] += float(0.8 * std::sin(2 * kPi * ph) * std::exp(-t * 8.0));
      }
    } else { // snare
      for (int i = 0; i < int(0.2 * sr) && s + i < n; ++i) {
        const double t = double(i) / sr;
        a.left[s + i] += float((0.4 * u(g) + 0.3 * std::sin(2 * kPi * 190.0 * t)) * std::exp(-t * 18.0));
      }
    }
  }
}
}

Audio makeTone(const std::string& name, unsigned sr) {
  Audio a; a.sampleRate = sr;
  a.left.assign(size_t(8.0 * sr), 0.0f);
  if (name == "pluck") pluck(a, sr);
  else if (name == "chord") chord(a, sr);
  else if (name == "drums") drums(a, sr);
  else throw std::invalid_argument("unknown tone: " + name);
  a.right = a.left;
  return a;
}
}
