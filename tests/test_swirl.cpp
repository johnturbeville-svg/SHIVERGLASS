#include <doctest/doctest.h>
#include "Swirl.h"
#include "EngineRun.h"
#include "TestSignals.h"
using namespace sgt;
static constexpr float SR = 48000.0f;

TEST_CASE("swirl amount 0 is neutral") {
  sg::Swirl s; s.prepare(SR);
  for (int i = 0; i < 48000; ++i) {
    auto o = s.next(0);
    REQUIRE(o.panL == doctest::Approx(1.0f)); REQUIRE(o.panR == doctest::Approx(1.0f)); REQUIRE(o.centsOffset == 0.0f);
  }
}

TEST_CASE("swirl amount 1 rotates and wobble stays within 15 cents") {
  sg::Swirl s; s.prepare(SR);
  float lo = 1e9f, hi = -1e9f, maxCents = 0;
  for (int i = 0; i < 10 * 48000; ++i) {
    auto o = s.next(1);
    const float r = db(o.panL) - db(o.panR); lo = std::min(lo, r); hi = std::max(hi, r);
    maxCents = std::max(maxCents, std::abs(o.centsOffset));
  }
  CHECK(hi - lo > 6.0f);
  CHECK(maxCents <= 15.0f); CHECK(maxCents > 10.0f);
}

TEST_CASE("engine swirl moves the wet signal between channels") {
  sg::Params p; p.reverse = false; p.pitchA = 0; p.feedback = 0; p.mix = 1; p.swirl = 1; p.width = 0;
  auto [l, r] = runStereo(p, noise(10 * 48000));
  float lo = 1e9f, hi = -1e9f;
  for (int w = 1; w < 100; ++w) {
    const float d = db(rms(slice(l, w * 4800, (w + 1) * 4800))) - db(rms(slice(r, w * 4800, (w + 1) * 4800)));
    lo = std::min(lo, d); hi = std::max(hi, d);
  }
  CHECK(hi - lo > 6.0f);
}
