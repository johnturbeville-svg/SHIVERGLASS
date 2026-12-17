#include <doctest/doctest.h>
#include "Stutter.h"
#include "TestSignals.h"
using namespace sgt;
static constexpr float SR = 48000.0f;

static std::vector<float> stutter(const std::vector<float>& in, float splice, float prob, unsigned seed = 1) {
  sg::Stutter s; s.prepare(SR, 2 * 48000); s.setSeed(seed);
  std::vector<float> out(in.size());
  for (size_t i = 0; i < in.size(); ++i) { out[i] = s.process(0, in[i], splice, prob); s.process(1, in[i], splice, prob); }
  return out;
}

TEST_CASE("stutter probability 0 is passthrough") {
  auto in = noise(48000); auto out = stutter(in, 4800, 0);
  for (size_t i = 0; i < in.size(); ++i) REQUIRE(out[i] == in[i]);
}

TEST_CASE("stutter probability 1 repeats a fragment in every splice") {
  const int S = 4800; auto in = noise(20 * S); auto out = stutter(in, S, 1);
  for (int b = 0; b < 20; ++b) {
    float bestErr = 1e9f;
    for (int n : {2, 3, 4, 6, 8}) {
      const int F = S / n; double err = 0;
      for (int k = 200; k < F - 200; ++k) err += std::abs(out[b * S + F + k] - out[b * S + k]);
      bestErr = std::min(bestErr, float(err / (F - 400)));
    }
    CAPTURE(b);
    CHECK(bestErr < 1e-4f);
  }
}

TEST_CASE("stutter is deterministic per seed") {
  auto in = noise(20 * 4800);
  auto a = stutter(in, 4800, 0.5f, 1), b = stutter(in, 4800, 0.5f, 1), c = stutter(in, 4800, 0.5f, 2);
  CHECK(a == b);
  CHECK(a != c);
}

TEST_CASE("stutter does not click") {
  auto out = stutter(sine(220, SR, 10 * 48000), 4800, 1);
  CHECK(maxJump(out) < 0.1f);
}

#include "EngineRun.h"
TEST_CASE("engine stutter changes the wet signal") {
  sg::Params p; p.reverse = false; p.pitchA = 0; p.feedback = 0; p.mix = 1; p.spliceMs = 100;
  auto plainOut = runStereo(p, noise(48000)).first;
  p.stutter = 1;
  auto stut = runStereo(p, noise(48000)).first;
  double diff = 0; for (size_t i = 0; i < plainOut.size(); ++i) diff += std::abs(plainOut[i] - stut[i]);
  CHECK(diff / plainOut.size() > 0.05);
}
