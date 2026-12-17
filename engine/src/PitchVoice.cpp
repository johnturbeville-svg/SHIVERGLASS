#include "PitchVoice.h"
#include <cmath>
#include <numbers>
namespace sg {
void PitchVoice::prepare(double sr) {
  searchMax = int(0.010 * sr);   // up to 10 ms of alignment nudge
  window = int(0.010 * sr);      // 10 ms correlation window
  reset();
}
void PitchVoice::reset() { phase = 0; offset[0] = offset[1] = 0; }

// With r = 2^(st/12): forward ago = 1 + |1-r|*S*(r>1 ? 1-p : p); reverse ago = 1 + (1+r)*S*p.
double PitchVoice::ago(double p, double S, double r, bool reverse) const {
  return reverse ? 1.0 + (1.0 + r) * S * p
                 : 1.0 + std::abs(1.0 - r) * S * (r > 1.0 ? 1.0 - p : p);
}

// When a head starts a new slice, pick the extra lag (0..searchMax) whose recent material best
// matches what the other head is reading, so the crossfade doesn't cancel (WSOLA-style).
double PitchVoice::align(const RingBuffer& rb, int ch, double agoNew, double agoOther) const {
  const int lim = rb.size() - 8;
  if (agoOther + window >= lim) return 0.0;
  double best = 0.0, bestScore = 0.0;
  for (int d = 0; d <= searchMax; d += 2) {
    if (agoNew + d + window >= lim) break;
    double c = 0, e = 0;
    for (int j = 0; j < window; j += 3) {
      const float a = rb.readHermite(ch, agoOther + j);
      const float b = rb.readHermite(ch, agoNew + d + j);
      c += double(a) * b; e += double(b) * b;
    }
    if (e > 1e-12) { const double s = c / std::sqrt(e); if (s > bestScore) { bestScore = s; best = d; } }
  }
  return best;
}

// Two read heads half a splice apart, each faded with sin^2 so the pair always sums to 1.
float PitchVoice::process(const RingBuffer& rb, int ch, float spliceSamples, float semitones, bool reverse) {
  const double S = spliceSamples < 1.0f ? 1.0 : spliceSamples;
  const double r = std::pow(2.0, semitones / 12.0);
  const double next = phase + 1.0 / S;
  // Detect a head wrapping to the start of a new slice during this sample.
  for (int h = 0; h < 2; ++h) {
    const double pPrev = std::fmod(phase + 0.5 * h, 1.0), pNow = std::fmod(next + 0.5 * h, 1.0);
    if (pNow < pPrev) {
      const double pOther = std::fmod(next + 0.5 * (1 - h), 1.0);
      offset[h] = align(rb, ch, ago(pNow, S, r, reverse), ago(pOther, S, r, reverse) + offset[1 - h]);
    }
  }
  phase = next - std::floor(next);
  float out = 0.0f;
  for (int h = 0; h < 2; ++h) {
    const double p = std::fmod(phase + 0.5 * h, 1.0);
    const double s = std::sin(std::numbers::pi * p);
    out += float(s * s) * rb.readHermite(ch, ago(p, S, r, reverse) + offset[h]);
  }
  return out;
}
}
