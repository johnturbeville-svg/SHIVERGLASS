#include "DelayLine.h"
#include <algorithm>
#include <cmath>
namespace sg {
void DelayLine::allocate(int channels, int maxSamples) {
  n = std::max(4, maxSamples + 2);
  data.assign(channels, std::vector<float>(n, 0.0f)); pos.assign(channels, 0);
}
void DelayLine::clear() { for (auto& c : data) std::fill(c.begin(), c.end(), 0.0f); std::fill(pos.begin(), pos.end(), 0); }
float DelayLine::process(int ch, float x, float delaySamples) {
  auto& d = data[ch]; int& w = pos[ch];
  d[w] = x;
  const float dl = std::clamp(delaySamples, 0.0f, float(n - 2));
  const int i = int(dl); const float f = dl - float(i);
  int a = w - i; if (a < 0) a += n;
  int b = a - 1; if (b < 0) b += n;
  const float y = d[a] + f * (d[b] - d[a]);
  if (++w >= n) w = 0;
  return y;
}
}
