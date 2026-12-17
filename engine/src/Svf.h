#pragma once
namespace sg {
// 12 dB/oct state-variable filter (TPT / Cytomic form), Q = 0.707. One instance = one channel, one mode.
class Svf {
public:
  void prepare(double sampleRate);
  void reset();
  float lowpass(float x, float hz);
  float highpass(float x, float hz);
private:
  void tick(float x, float hz, float& low, float& band);
  double sr = 48000; float ic1 = 0, ic2 = 0, lastHz = -1, a1 = 0, a2 = 0, a3 = 0;
};
}
