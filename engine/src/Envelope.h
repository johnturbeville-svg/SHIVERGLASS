#pragma once
namespace sg {
// Peak envelope follower (attack 1 ms, release 80 ms) with an onset flag: true on the sample the
// envelope rises above -40 dBFS after having been below it for at least 150 ms.
class Envelope {
public:
  void prepare(double sampleRate);
  void reset();
  float process(float absInput);
  bool onset() const { return onsetFlag; }
  float value() const { return env; }
private:
  float env = 0, att = 0, rel = 0; int quietSamples = 0, rearmSamples = 0; bool above = false, onsetFlag = false;
};
}
