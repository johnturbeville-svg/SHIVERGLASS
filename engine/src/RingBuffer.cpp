#include "RingBuffer.h"
#include <algorithm>
#include <cmath>
namespace sg {
void RingBuffer::allocate(int channels, int size) {
  n = 8; while (n < size) n <<= 1;
  mask = n - 1;
  data.assign(channels, std::vector<float>(n, 0.0f));
  pos = 0;
}
void RingBuffer::clear() { for (auto& c : data) std::fill(c.begin(), c.end(), 0.0f); pos = 0; }

// samplesAgo = 0 is the most recently written sample. 4-point Hermite interpolation.
float RingBuffer::readHermite(int ch, double samplesAgo) const {
  samplesAgo = std::clamp(samplesAgo, 1.0, double(n - 3));
  const double readPos = double(pos - 1) - samplesAgo;
  const double fl = std::floor(readPos);
  const float t = float(readPos - fl);
  const int i1 = int(fl) & mask;
  const auto& d = data[ch];
  const float y0 = d[(i1 - 1) & mask], y1 = d[i1], y2 = d[(i1 + 1) & mask], y3 = d[(i1 + 2) & mask];
  const float c1 = 0.5f * (y2 - y0);
  const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
  const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
  return ((c3 * t + c2) * t + c1) * t + y1;
}
}
