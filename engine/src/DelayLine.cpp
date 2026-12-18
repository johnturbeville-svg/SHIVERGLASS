#include "DelayLine.h"
#include <algorithm>
#include <cmath>
namespace sg {
void DelayLine::allocate(int channels, int maxSamples, int fadeSamples) {
  n = std::max(4, maxSamples + 2);
  fadeLen = std::max(1, fadeSamples);
  data.assign(channels, std::vector<float>(n, 0.0f)); pos.assign(channels, 0); taps.assign(channels, Tap{});
}
void DelayLine::clear() {
  for (auto& c : data) std::fill(c.begin(), c.end(), 0.0f);
  std::fill(pos.begin(), pos.end(), 0);
  for (auto& t : taps) t.fadePos = -1;
}
void DelayLine::jumpTo(float d) {
  const float c = std::clamp(d, 0.0f, float(n - 2));
  for (auto& t : taps) { t.cur = t.next = c; t.fadePos = -1; }
}
// Reads relative to the sample just written at pos[ch] (before advancing).
float DelayLine::read(int ch, float delaySamples) const {
  const auto& d = data[ch]; const int w = pos[ch];
  const int i = int(delaySamples); const float f = delaySamples - float(i);
  int a = w - i; if (a < 0) a += n;
  int b = a - 1; if (b < 0) b += n;
  return d[a] + f * (d[b] - d[a]);
}
float DelayLine::process(int ch, float x, float delaySamples) {
  data[ch][pos[ch]] = x;
  Tap& t = taps[ch];
  const float target = std::clamp(delaySamples, 0.0f, float(n - 2));
  if (t.fadePos < 0 && std::abs(target - t.cur) >= 1.0f) { t.next = target; t.fadePos = 0; }
  float y;
  if (t.fadePos >= 0) {
    const float g = float(t.fadePos) / float(fadeLen);
    y = read(ch, t.cur) + g * (read(ch, t.next) - read(ch, t.cur));
    if (++t.fadePos >= fadeLen) { t.cur = t.next; t.fadePos = -1; }
  } else {
    y = read(ch, t.cur);
  }
  if (++pos[ch] >= n) pos[ch] = 0;
  return y;
}
}
