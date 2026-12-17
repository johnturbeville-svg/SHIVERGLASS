#pragma once
#include <vector>
namespace sg {
class RingBuffer {
public:
  void allocate(int channels, int size);
  void clear();
  void write(int ch, float x);
  void advance();
  float readHermite(int ch, double samplesAgo) const;
  int size() const { return n; }
private:
  std::vector<std::vector<float>> data; int n = 0, pos = 0;
};
}
