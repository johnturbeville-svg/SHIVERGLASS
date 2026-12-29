#pragma once
// Bridges a host's double buffers (any block size, mono or stereo) to sg::Engine's float stereo.
#include "sg/Engine.h"
#include <vector>

namespace sg {
class HostAdapter {
public:
  // Allocates only when the rate changes or the block grows; otherwise just clears the engine state.
  void prepare(double sampleRate, int maxBlock);
  void setTempo(double bpm) { engine_.setTempo(bpm); }
  void setParams(const Params& p) { engine_.setParams(p); }
  // nIn/nOut in {1,2}; any nFrames >= 0 (processed in chunks of maxBlock). in and out may alias.
  void process(double* const* in, int nIn, double* const* out, int nOut, int nFrames);
  // After the host bypassed us: drop the old echoes and fade from dry (what bypass passed through) to processed.
  void resume();
  Engine& engine() { return engine_; }
private:
  Engine engine_;
  std::vector<float> l_, r_, dryL_, dryR_;
  int maxBlock_ = 0;
  double sampleRate_ = 0;
  int fadeLen_ = 1, fadePos_ = 0;   // fadePos_ == fadeLen_ means no fade running
};
}
