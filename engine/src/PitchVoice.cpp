#include "PitchVoice.h"
#include <algorithm>
#include <cmath>
#include <numbers>
namespace sg {
void PitchVoice::prepare(double sr, double offset) {
  maxSearch = int(0.010 * sr);   // up to 10 ms of alignment nudge
  maxWindow = int(0.010 * sr);   // up to 10 ms correlation window
  stride = std::max(1, int(std::lround(sr / 48000.0))); // keeps search cost constant across sample rates
  phaseOffset = offset - std::floor(offset);
  reset();
}
void PitchVoice::reset() {
  phase = phaseOffset; lastSemis = 1e9; ratio = 1;
  agoH[0] = agoH[1] = 1; revH[0] = revH[1] = false; primed = false;
}

long PitchVoice::alignCostPerCall(double S) const {
  const int range = std::min(maxSearch, int(S * 0.5));
  const int window = std::max(16, std::min(maxWindow, int(S * 0.5)));
  const int step = 8 * stride; // ~6 kHz effective rate: plenty to line up pitch periods
  const long perScore = 2L * ((window + step - 1) / step);
  return perScore * (range / step + 1 + 7);
}

// When a head starts a new slice, pick the extra lag whose recent material best matches what the
// other head is reading, so the crossfade doesn't cancel (WSOLA-style). Range and window scale with
// the splice (max 10 ms); coarse pass every 8*stride samples, then a fine pass +-3*stride.
double PitchVoice::align(const RingBuffer& rb, int ch, double agoNew, double agoOther, double S) const {
  const int range = std::min(maxSearch, int(S * 0.5));
  const int window = std::max(16, std::min(maxWindow, int(S * 0.5)));
  const int step = 8 * stride; // ~6 kHz effective rate: plenty to line up pitch periods
  const int lim = rb.size() - 8;
  const int aO = int(agoOther), aN = int(agoNew);
  if (aO + window >= lim || range < 2) return 0.0;
  auto score = [&](int d) {
    if (aN + d + window >= lim || aN + d < 0) return -1e30;
    double c = 0, e = 0;
    for (int j = 0; j < window; j += step) {
      const float a = rb.readInt(ch, aO + j), b = rb.readInt(ch, aN + d + j);
      c += double(a) * b; e += double(b) * b;
    }
    return e > 1e-12 ? c / std::sqrt(e) : 0.0;
  };
  int best = 0; double bestScore = 0.0;
  for (int d = 0; d <= range; d += step) { const double s = score(d); if (s > bestScore) { bestScore = s; best = d; } }
  const int coarse = best;
  for (int k = -3; k <= 3; ++k) {
    const int d = coarse + k * stride;
    if (d < 0 || d > range || k == 0) continue;
    const double s = score(d); if (s > bestScore) { bestScore = s; best = d; }
  }
  return best;
}

void PitchVoice::startSlice(int h, const RingBuffer& rb, int ch, double S, double r, bool reverse) {
  revH[h] = reverse;
  const double start = (!reverse && r > 1.0) ? 1.0 + (r - 1.0) * S : 1.0;
  agoH[h] = start + align(rb, ch, start, agoH[1 - h], S);
}

float PitchVoice::process(const RingBuffer& rb, int ch, float spliceSamples, float semitones, bool reverse) {
  const double S = spliceSamples < 1.0f ? 1.0 : spliceSamples;
  if (semitones != lastSemis) { lastSemis = semitones; ratio = std::pow(2.0, semitones / 12.0); }
  const double r = ratio;
  const double lim = double(rb.size() - 4);
  if (!primed) { // place both heads where they'd be at their current phase, in the current direction
    primed = true;
    for (int h = 0; h < 2; ++h) {
      const double p = std::fmod(phase + 0.5 * h, 1.0);
      revH[h] = reverse;
      agoH[h] = reverse ? 1.0 + (1.0 + r) * S * p : 1.0 + std::abs(1.0 - r) * S * (r > 1.0 ? 1.0 - p : p);
    }
  }
  const double next = phase + 1.0 / S;
  for (int h = 0; h < 2; ++h) {
    const double pPrev = std::fmod(phase + 0.5 * h, 1.0), pNow = std::fmod(next + 0.5 * h, 1.0);
    if (pNow < pPrev) startSlice(h, rb, ch, S, r, reverse);
    else agoH[h] = std::clamp(agoH[h] + (revH[h] ? 1.0 + r : 1.0 - r), 1.0, lim);
  }
  phase = next - std::floor(next);
  const double s = std::sin(std::numbers::pi * phase);
  const float w0 = float(s * s), w1 = 1.0f - w0;
  return w0 * rb.readHermite(ch, agoH[0]) + w1 * rb.readHermite(ch, agoH[1]);
}
}
