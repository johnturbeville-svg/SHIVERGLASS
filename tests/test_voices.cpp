#include <doctest/doctest.h>
#include "EngineRun.h"
#include "TestSignals.h"
using namespace sgt;
static constexpr float SR = 48000.0f;

static sg::Params twoVoices(float blend, float width) {
  sg::Params p; p.reverse = false; p.pitchA = 0; p.pitchB = 12; p.blend = blend; p.width = width;
  p.feedback = 0; p.mix = 1; p.spliceMs = 100; return p;
}

TEST_CASE("blend 0 has no voice B") {
  auto [l, r] = runStereo(twoVoices(0, 0.7f), sine(220, SR, 96000));
  CHECK(dominantFreq(slice(l, 24000, 72000), SR) == doctest::Approx(220).epsilon(0.01));
  CHECK(dominantFreq(slice(r, 24000, 72000), SR) == doctest::Approx(220).epsilon(0.01));
}

TEST_CASE("blend 1 is voice B") {
  auto [l, r] = runStereo(twoVoices(1, 0.7f), sine(220, SR, 96000));
  CHECK(dominantFreq(slice(l, 24000, 72000), SR) == doctest::Approx(440).epsilon(0.01));
}

TEST_CASE("width 1 puts voice A left and voice B right") {
  auto [l, r] = runStereo(twoVoices(0.5f, 1), sine(220, SR, 96000));
  CHECK(dominantFreq(slice(l, 24000, 72000), SR) == doctest::Approx(220).epsilon(0.01));
  CHECK(dominantFreq(slice(r, 24000, 72000), SR) == doctest::Approx(440).epsilon(0.01));
}

TEST_CASE("width 0 is mono") {
  auto p = twoVoices(0.5f, 0); p.reverse = true;
  auto [l, r] = runStereo(p, noise(48000), noise(48000, 0.5f, 99));
  float worst = 0; for (size_t i = 0; i < l.size(); ++i) worst = std::max(worst, std::abs(l[i] - r[i]));
  CHECK(worst < 1e-5f);
}

TEST_CASE("width with a single voice stays centred but decorrelated") {
  auto p = twoVoices(0, 1); p.reverse = true; p.pitchA = 12;
  auto [l, r] = runStereo(p, noise(96000));
  const float rl = rms(slice(l, 24000, 96000)), rr = rms(slice(r, 24000, 96000));
  CHECK(std::abs(db(rl) - db(rr)) < 1.5f);
  float worst = 0; for (size_t i = 24000; i < l.size(); ++i) worst = std::max(worst, std::abs(l[i] - r[i]));
  CHECK(worst > 0.01f);
}
