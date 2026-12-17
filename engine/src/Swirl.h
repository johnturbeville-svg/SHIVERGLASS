#pragma once
namespace sg {
// Slow sine LFO: rate 0.1 + 0.9*amount Hz. Pans the wet signal around the stereo field
// (gains are 1/1 at centre) and wobbles pitch by up to +-15*amount cents.
class Swirl {
public:
  struct Out { float panL, panR, centsOffset; };
  void prepare(double sampleRate);
  void reset();
  Out next(float amount);
private:
  double sr = 48000, phase = 0;
};
}
