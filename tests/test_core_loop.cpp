#include <doctest/doctest.h>
#include "sg/Engine.h"
#include "TestSignals.h"

using namespace sgt;
static constexpr float SR = 48000.0f;

static sg::Params cleanDelay() {
  sg::Params p; p.pitchA = 0; p.reverse = false; p.spliceMs = 100; p.delayMs = 200;
  p.feedback = 0; p.mix = 1; return p;
}
static std::vector<float> run(const sg::Params& p, std::vector<float> in) {
  sg::Engine e; e.prepare(SR, 512); e.setParams(p);
  auto r = in; e.process(in.data(), r.data(), (int)in.size()); return in;
}

TEST_CASE("clean delay returns impulse at exactly Delay") {
  auto out = run(cleanDelay(), impulse(48000, 0));
  const int pk = argPeak(out, 0, 48000);
  CHECK(std::abs(pk - 9600) <= 96);
  std::vector<float> outside;
  for (int i = 0; i < 48000; ++i) if (std::abs(i - pk) > 960) outside.push_back(out[i]);
  CHECK(rms(outside) < 0.01f);
}

TEST_CASE("feedback 0.5 halves each repeat") {
  auto p = cleanDelay(); p.feedback = 0.5f;
  auto out = run(p, impulse(48000, 0));
  const float a = peak(slice(out, 9000, 10200)), b = peak(slice(out, 18600, 19800));
  CHECK(a > 0.3f);
  CHECK(b / a > 0.35f); CHECK(b / a < 0.65f);
}

TEST_CASE("feedback 1 with pitch +12 stays bounded for 60 s") {
  sg::Params p; p.pitchA = 12; p.feedback = 1; p.mix = 1;
  auto in = noise(60 * 48000); std::fill(in.begin() + 24000, in.end(), 0.0f);
  auto out = run(p, in);
  CHECK_FALSE(hasNaN(out));
  CHECK(peak(out) <= 2.0f);
}

TEST_CASE("high cut 1 kHz darkens the wet signal") {
  auto p = cleanDelay(); p.delayMs = 0; p.highCutHz = 1000;
  auto out = slice(run(p, noise(96000)), 4800, 96000);
  const float low = bandPower(out, SR, {300, 500, 700});
  const float high = bandPower(out, SR, {5000, 7000, 9000});
  CHECK(10 * std::log10(low / high) >= 20.0f);
}

TEST_CASE("low cut 1 kHz thins the wet signal") {
  auto p = cleanDelay(); p.delayMs = 0; p.lowCutHz = 1000;
  auto out = slice(run(p, noise(96000)), 4800, 96000);
  const float low = bandPower(out, SR, {100, 150, 200});
  const float high = bandPower(out, SR, {5000, 7000, 9000});
  CHECK(10 * std::log10(high / low) >= 20.0f);
}
