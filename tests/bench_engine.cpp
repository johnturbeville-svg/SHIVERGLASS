// sg_bench: real-time factor of the engine with all features on. Usage: sg_bench [spliceMs]
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "sg/Engine.h"
#include "TestSignals.h"
int main(int argc, char** argv) {
  const float sr = 48000; const int secs = 60, block = 256;
  sg::Params p; p.pitchA = 12; p.pitchB = 7; p.blend = 0.4f; p.feedback = 0.6f; p.smear = 0.4f; p.swirl = 0.5f;
  p.stutter = 0.5f; p.bloomMs = 300; p.duck = 0.3f; p.gateDb = -50; p.delayMs = 120; p.vintage = true; p.mix = 0.6f;
  p.spliceMs = argc > 1 ? float(std::atof(argv[1])) : 250.0f;
  sg::Engine e; e.prepare(sr, block); e.setParams(p);
  auto l = sgt::noise(int(sr) * secs), r = l;
  const auto t0 = std::chrono::steady_clock::now();
  for (int i = 0; i < (int)l.size(); i += block) e.process(l.data() + i, r.data() + i, block);
  const double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  std::printf("splice %.0f ms: %.2f s for %d s audio -> %.2f%% of one core\n", p.spliceMs, el, secs, 100.0 * el / secs);
}
