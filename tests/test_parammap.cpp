#include <doctest/doctest.h>
#include "ParamMap.h"
#include <cstring>

using namespace sg;

TEST_CASE("defaults match engine defaults") {
  const Params p = paramsFromValues(defaultValues()), d{};
  CHECK(p.spliceMs == doctest::Approx(d.spliceMs)); CHECK(p.delayMs == doctest::Approx(d.delayMs));
  CHECK(p.spliceSync == d.spliceSync); CHECK(p.delaySync == d.delaySync); CHECK(p.reverse == d.reverse);
  CHECK(p.pitchA == doctest::Approx(d.pitchA)); CHECK(p.pitchB == doctest::Approx(d.pitchB));
  CHECK(p.blend == doctest::Approx(d.blend)); CHECK(p.feedback == doctest::Approx(d.feedback));
  CHECK(p.smear == doctest::Approx(d.smear)); CHECK(p.swirl == doctest::Approx(d.swirl));
  CHECK(p.stutter == doctest::Approx(d.stutter)); CHECK(p.bloomMs == doctest::Approx(d.bloomMs));
  CHECK(p.width == doctest::Approx(d.width)); CHECK(p.freeze == d.freeze); CHECK(p.mix == doctest::Approx(d.mix));
  CHECK(p.lowCutHz == doctest::Approx(d.lowCutHz)); CHECK(p.highCutHz == doctest::Approx(d.highCutHz));
  CHECK(p.gateDb == doctest::Approx(d.gateDb)); CHECK(p.duck == doctest::Approx(d.duck));
  CHECK(p.vintage == d.vintage); CHECK(p.outputDb == doctest::Approx(d.outputDb));
}

TEST_CASE("percent and enum mapping") {
  auto v = defaultValues();
  v[kFeedback] = 75; v[kDelaySync] = 12; v[kReverse] = 0; v[kFreeze] = 0.6;
  const Params p = paramsFromValues(v);
  CHECK(p.feedback == doctest::Approx(0.75f));
  CHECK(p.delaySync == NoteValue::N1_4);
  CHECK_FALSE(p.reverse);
  CHECK(p.freeze);
}

TEST_CASE("every spec has min < max and default inside") {
  for (int i = 0; i < kNumParams; ++i) {
    const auto& s = paramSpec(i);
    CAPTURE(s.name);
    CHECK(s.min < s.max);
    CHECK(s.def >= s.min); CHECK(s.def <= s.max);
  }
}

TEST_CASE("note names match NoteValue order") {
  CHECK(std::strcmp(noteValueNames()[0], "Off") == 0);
  CHECK(std::strcmp(noteValueNames()[12], "1/4") == 0);
  CHECK(std::strcmp(noteValueNames()[17], "1 bar") == 0);
}

#include "Layout.h"
#include <algorithm>

TEST_CASE("every parameter has exactly one UI slot") {
  auto order = kLayoutOrder;
  std::sort(order.begin(), order.end());
  for (int i = 0; i < kNumParams; ++i) CHECK(order[size_t(i)] == i);
}

#include <cmath>
TEST_CASE("non-finite switch and menu values keep the previous setting") {
  Params prev; prev.freeze = true; prev.reverse = false; prev.vintage = true;
  prev.spliceSync = NoteValue::N1_4; prev.delaySync = NoteValue::N1_8; prev.mix = 0.3f;
  auto v = defaultValues();
  v[kFreeze] = NAN; v[kReverse] = INFINITY; v[kVintage] = NAN; v[kSpliceSync] = NAN; v[kDelaySync] = -INFINITY; v[kMix] = NAN;
  const Params p = paramsFromValues(v, prev);
  CHECK(p.freeze); CHECK_FALSE(p.reverse); CHECK(p.vintage);
  CHECK(p.spliceSync == NoteValue::N1_4); CHECK(p.delaySync == NoteValue::N1_8);
  CHECK(p.mix == doctest::Approx(0.3f));
}
