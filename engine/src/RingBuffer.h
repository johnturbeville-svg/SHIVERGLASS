#pragma once
#include <vector>
namespace sg {
// Stereo circular buffer; size is rounded up to a power of two so indexing is a mask.
class RingBuffer {
public:
  void allocate(int channels, int size);
  void clear();
  void write(int ch, float x) { data[ch][pos] = x; }
  void advance() { pos = (pos + 1) & mask; }
  float readHermite(int ch, double samplesAgo) const;
  // Integer read, samplesAgo >= 0 (0 = most recent). No bounds clamp: caller keeps it < size().
  float readInt(int ch, int samplesAgo) const { return data[ch][(pos - 1 - samplesAgo) & mask]; }
  int size() const { return n; }
private:
  std::vector<std::vector<float>> data; int n = 0, mask = 0, pos = 0;
};
}
