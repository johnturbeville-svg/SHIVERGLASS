#include <doctest/doctest.h>
#include <stdexcept>
#include "PresetJson.h"

TEST_CASE("json round trip keeps every field") {
  sg::Params p; p.spliceMs = 123; p.delayMs = 456; p.spliceSync = sg::NoteValue::N1_8T; p.delaySync = sg::NoteValue::Bar1;
  p.reverse = false; p.pitchA = -5; p.pitchB = 19; p.blend = 0.3f; p.feedback = 0.9f; p.smear = 0.2f; p.swirl = 0.4f;
  p.stutter = 0.6f; p.bloomMs = 700; p.width = 0.1f; p.freeze = true; p.mix = 0.8f; p.lowCutHz = 150; p.highCutHz = 6000;
  p.gateDb = -30; p.duck = 0.5f; p.vintage = true; p.outputDb = -3;
  const sg::Params q = sg::paramsFromJson(sg::paramsToJson(p));
  CHECK(q.spliceMs == 123); CHECK(q.delayMs == 456); CHECK(q.spliceSync == sg::NoteValue::N1_8T); CHECK(q.delaySync == sg::NoteValue::Bar1);
  CHECK(q.reverse == false); CHECK(q.pitchA == -5); CHECK(q.pitchB == 19); CHECK(q.blend == doctest::Approx(0.3));
  CHECK(q.feedback == doctest::Approx(0.9)); CHECK(q.smear == doctest::Approx(0.2)); CHECK(q.swirl == doctest::Approx(0.4));
  CHECK(q.stutter == doctest::Approx(0.6)); CHECK(q.bloomMs == 700); CHECK(q.width == doctest::Approx(0.1)); CHECK(q.freeze == true);
  CHECK(q.mix == doctest::Approx(0.8)); CHECK(q.lowCutHz == 150); CHECK(q.highCutHz == 6000); CHECK(q.gateDb == -30);
  CHECK(q.duck == doctest::Approx(0.5)); CHECK(q.vintage == true); CHECK(q.outputDb == -3);
}

TEST_CASE("missing keys use defaults") {
  const sg::Params q = sg::paramsFromJson(nlohmann::json{{"pitchA", 5}});
  const sg::Params d;
  CHECK(q.pitchA == 5); CHECK(q.spliceMs == d.spliceMs); CHECK(q.reverse == d.reverse); CHECK(q.mix == d.mix);
}

TEST_CASE("bad NoteValue string throws") {
  CHECK_THROWS_AS(sg::paramsFromJson(nlohmann::json{{"spliceSync", "1/5"}}), std::invalid_argument);
}
