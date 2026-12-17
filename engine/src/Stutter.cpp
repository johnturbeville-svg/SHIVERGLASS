#include "Stutter.h"
#include <algorithm>
namespace sg {
namespace { constexpr int kCounts[5] = {2, 3, 4, 6, 8}; }

void Stutter::prepare(double sr, int maxSamples) {
  fade = std::max(1, int(0.002 * sr));
  for (auto& c : chans) c.frag.assign(std::max(1, maxSamples), 0.0f);
  reset();
}
void Stutter::reset() {
  for (auto& c : chans) { std::fill(c.frag.begin(), c.frag.end(), 0.0f); c.pos = c.periodLen = c.n = c.F = 0; c.prevStutter = false; }
  decidedN = 0;
}
void Stutter::setSeed(uint32_t s) { rng.seed(s); }

float Stutter::process(int ch, float x, float spliceSamples, float probability) {
  Chan& c = chans[ch];
  if (c.pos >= c.periodLen) { // splice boundary: start a new period
    if (ch == 0) {
      std::uniform_real_distribution<float> u(0.0f, 1.0f);
      std::uniform_int_distribution<int> pick(0, 4);
      const float roll = u(rng); const int k = pick(rng); // always draw both: keeps the sequence seed-stable
      decidedN = roll < probability ? kCounts[k] : 0;
    }
    c.prevStutter = c.n > 0;
    const int S = std::clamp(int(spliceSamples), 1, (int)c.frag.size());
    c.n = decidedN;
    c.F = c.n > 0 ? std::max(1, S / c.n) : S;
    c.periodLen = c.n > 0 ? c.F * c.n : S;
    c.pos = 0;
  }
  const int pos = c.pos++;
  const float fadeF = float(fade);
  if (c.n == 0) {
    if (!c.prevStutter) return x;
    return x * std::min(1.0f, float(pos + 1) / fadeF); // fade back in after a stutter
  }
  const int seg = pos / c.F, k = pos % c.F;
  float env = std::min(1.0f, float(c.F - k) / fadeF);           // fade out at every fragment end
  if (seg > 0 || c.prevStutter) env = std::min(env, float(k + 1) / fadeF); // fade in where we switched
  if (seg == 0) { c.frag[k] = x; return x * env; }
  return c.frag[k] * env;
}
}
