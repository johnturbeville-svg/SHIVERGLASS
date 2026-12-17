#include <doctest/doctest.h>
#include "Sync.h"
#include "EngineRun.h"
#include "TestSignals.h"
using namespace sgt;
using sg::NoteValue;

TEST_CASE("quarter note at 120 BPM is 500 ms") { CHECK(sg::noteToMs(NoteValue::N1_4, 120) == doctest::Approx(500)); }
TEST_CASE("eighth triplet at 120 BPM") { CHECK(sg::noteToMs(NoteValue::N1_8T, 120) == doctest::Approx(166.667).epsilon(1e-4)); }
TEST_CASE("dotted quarter at 120 BPM is 750 ms") { CHECK(sg::noteToMs(NoteValue::N1_4D, 120) == doctest::Approx(750)); }
TEST_CASE("sixty-fourth at 120 BPM") { CHECK(sg::noteToMs(NoteValue::N1_64, 120) == doctest::Approx(31.25)); }
TEST_CASE("one bar at 60 BPM is capped at 2000 ms") { CHECK(sg::noteToMs(NoteValue::Bar1, 60) == doctest::Approx(2000)); }
TEST_CASE("bpm 0 falls back to 120") { CHECK(sg::noteToMs(NoteValue::N1_4, 0) == doctest::Approx(500)); }

TEST_CASE("engine uses synced delay") {
  sg::Params p; p.reverse = false; p.pitchA = 0; p.feedback = 0; p.mix = 1; p.spliceMs = 100;
  p.delayMs = 50; p.delaySync = NoteValue::N1_4;
  auto out = runStereo(p, impulse(48000), {}, 48000.0f, 512, 1, 120).first;
  CHECK(std::abs(argPeak(out, 0, 48000) - 24000) <= 96);
}

TEST_CASE("engine with sync and no tempo falls back to 120 BPM") {
  sg::Params p; p.reverse = false; p.pitchA = 0; p.feedback = 0; p.mix = 1; p.delaySync = NoteValue::N1_4;
  auto out = runStereo(p, impulse(48000), {}, 48000.0f, 512, 1, -1).first;
  CHECK_FALSE(hasNaN(out));
  CHECK(std::abs(argPeak(out, 0, 48000) - 24000) <= 96);
}
