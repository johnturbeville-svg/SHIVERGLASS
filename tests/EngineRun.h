#pragma once
#include "sg/Engine.h"
#include <vector>
#include <utility>
namespace sgt {
// Runs a fresh engine over stereo input (same signal both sides by default) in 512-sample blocks.
inline std::pair<std::vector<float>, std::vector<float>>
runStereo(const sg::Params& p, std::vector<float> l, std::vector<float> r = {}, float sr = 48000.0f,
          int block = 512, unsigned seed = 1, double bpm = 120) {
  if (r.empty()) r = l;
  sg::Engine e; e.prepare(sr, 512); e.setTempo(bpm); e.setSeed(seed); e.setParams(p);
  for (size_t i = 0; i < l.size(); i += block) {
    const int n = int(std::min<size_t>(block, l.size() - i));
    e.process(l.data() + i, r.data() + i, n);
  }
  return {l, r};
}
}
