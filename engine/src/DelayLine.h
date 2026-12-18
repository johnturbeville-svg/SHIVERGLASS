#pragma once
#include <vector>
namespace sg {
// Fractional delay. When the requested delay changes, it crossfades from the old tap to the new one
// over fadeSamples instead of sliding the tap (which would pitch-sweep the echoes).
class DelayLine {
public:
  void allocate(int channels, int maxSamples, int fadeSamples);
  void clear();
  void jumpTo(float delaySamples); // set the tap immediately, no crossfade
  // Writes x, returns the signal delaySamples ago (0 = x itself).
  float process(int ch, float x, float delaySamples);
private:
  float read(int ch, float d) const;
  struct Tap { float cur = 0, next = 0; int fadePos = -1; };
  std::vector<std::vector<float>> data; std::vector<int> pos; std::vector<Tap> taps;
  int n = 0, fadeLen = 1;
};
}
