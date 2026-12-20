#pragma once
// Bridges a host's double buffers (any block size, mono or stereo) to sg::Engine's float stereo.
#include "sg/Engine.h"
#include <vector>

namespace sg {
class HostAdapter {
public:
  void prepare(double sampleRate, int maxBlock);   // allocates; call off the audio thread
  void setTempo(double bpm) { engine_.setTempo(bpm); }
  void setParams(const Params& p) { engine_.setParams(p); }
  // nIn/nOut in {1,2}; any nFrames >= 0 (processed in chunks of maxBlock). in and out may alias.
  void process(double* const* in, int nIn, double* const* out, int nOut, int nFrames);
  Engine& engine() { return engine_; }
private:
  Engine engine_;
  std::vector<float> l_, r_;
  int maxBlock_ = 0;
};
}
