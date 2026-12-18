#include <doctest/doctest.h>
#include "Diffuser.h"
#include "EngineRun.h"
#include "TestSignals.h"
using namespace sgt;
static constexpr float SR = 48000.0f;

static std::vector<float> diffuse(const std::vector<float>& in, float amount) {
  sg::Diffuser d; d.prepare(SR);
  std::vector<float> out(in.size());
  for (size_t i = 0; i < in.size(); ++i) out[i] = d.process(0, in[i], amount);
  return out;
}
static double energy(const std::vector<float>& v, size_t from = 0, size_t to = SIZE_MAX) {
  double e = 0; for (size_t i = from; i < std::min(to, v.size()); ++i) e += double(v[i]) * v[i]; return e;
}

TEST_CASE("smear amount 0 is exact passthrough") {
  auto in = noise(4800); auto out = diffuse(in, 0);
  for (size_t i = 0; i < in.size(); ++i) REQUIRE(out[i] == in[i]);
}

TEST_CASE("smear amount 1 spreads an impulse") {
  auto out = diffuse(impulse(96000), 1);
  CHECK(energy(out, 0, 48) / energy(out) < 0.10);
  CHECK(energy(out, 2400) / energy(out) > 0.5); // most energy arrives after 50 ms
}

TEST_CASE("smear allpass chain preserves energy") {
  const double r = energy(diffuse(impulse(96000), 1));
  CHECK(r > 0.9); CHECK(r < 1.1);
}

TEST_CASE("engine smear blurs repeats") {
  sg::Params p; p.reverse = false; p.pitchA = 0; p.spliceMs = 100; p.delayMs = 200; p.feedback = 0; p.mix = 1;
  auto dry = runStereo(p, impulse(48000)).first;
  p.smear = 1;
  auto wet = runStereo(p, impulse(48000)).first;
  CHECK(peak(wet) < 0.5f * peak(dry));
}
