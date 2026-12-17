#include "PitchVoice.h"
#include <algorithm>
#include <cmath>
#include <numbers>
namespace sg {
void PitchVoice::prepare(double sr) {
  maxSearch = int(0.010 * sr);   // up to 10 ms of alignment nudge
  maxWindow = int(0.010 * sr);   // up to 10 ms correlation window
  reset();
}
void PitchVoice::reset() { phase = 0; offset[0] = offset[1] = 0; lastSemis = 1e9; ratio = 1; }

// With r = 2^(st/12): forward ago = 1 + |1-r|*S*(r>1 ? 1-p : p); reverse ago = 1 + (1+r)*S*p.
double PitchVoice::ago(double p, double S, double r, bool reverse) const {
  return reverse ? 1.0 + (1.0 + r) * S * p
                 : 1.0 + std::abs(1.0 - r) * S * (r > 1.0 ? 1.0 - p : p);
}

// When a head starts a new slice, pick the extra lag whose recent material best matches what the
// other head is reading, so the crossfade doesn't cancel (WSOLA-style). Search range and window
// scale with the splice (max 10 ms each); coarse pass every 4 samples, then a fine pass +-3.
double PitchVoice::align(const RingBuffer& rb, int ch, double agoNew, double agoOther, double S) const {
  const int range = std::min(maxSearch, int(S * 0.5));
  const int window = std::max(16, std::min(maxWindow, int(S * 0.5)));
  const int lim = rb.size() - 8;
  const int aO = int(agoOther), aN = int(agoNew);
  if (aO + window >= lim || range < 2) return 0.0;
  auto score = [&](int d) {
    if (aN + d + window >= lim || aN + d < 0) return -1e30;
    double c = 0, e = 0;
    for (int j = 0; j < window; j += 4) {
      const float a = rb.readInt(ch, aO + j), b = rb.readInt(ch, aN + d + j);
      c += double(a) * b; e += double(b) * b;
    }
    return e > 1e-12 ? c / std::sqrt(e) : 0.0;
  };
  int best = 0; double bestScore = 0.0;
  for (int d = 0; d <= range; d += 4) { const double s = score(d); if (s > bestScore) { bestScore = s; best = d; } }
  const int coarse = best;
  for (int d = std::max(0, coarse - 3); d <= std::min(range, coarse + 3); ++d) {
    const double s = score(d); if (s > bestScore) { bestScore = s; best = d; }
  }
  return best;
}

// Two read heads half a splice apart, faded with sin^2 and cos^2 so the pair always sums to 1.
float PitchVoice::process(const RingBuffer& rb, int ch, float spliceSamples, float semitones, bool reverse) {
  const double S = spliceSamples < 1.0f ? 1.0 : spliceSamples;
  if (semitones != lastSemis) { lastSemis = semitones; ratio = std::pow(2.0, semitones / 12.0); }
  const double r = ratio;
  const double next = phase + 1.0 / S;
  for (int h = 0; h < 2; ++h) {
    const double pPrev = std::fmod(phase + 0.5 * h, 1.0), pNow = std::fmod(next + 0.5 * h, 1.0);
    if (pNow < pPrev) {
      const double pOther = std::fmod(next + 0.5 * (1 - h), 1.0);
      offset[h] = align(rb, ch, ago(pNow, S, r, reverse), ago(pOther, S, r, reverse) + offset[1 - h], S);
    }
  }
  phase = next - std::floor(next);
  const double p0 = phase, p1 = phase < 0.5 ? phase + 0.5 : phase - 0.5;
  const double s = std::sin(std::numbers::pi * p0);
  const float w0 = float(s * s), w1 = 1.0f - w0;
  return w0 * rb.readHermite(ch, ago(p0, S, r, reverse) + offset[0])
       + w1 * rb.readHermite(ch, ago(p1, S, r, reverse) + offset[1]);
}
}
