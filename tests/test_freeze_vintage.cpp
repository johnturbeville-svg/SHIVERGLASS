#include <doctest/doctest.h>
#include "Vintage.h"
#include "EngineRun.h"
#include "TestSignals.h"
using namespace sgt;
static constexpr float SR = 48000.0f;

// Runs the engine, switching to 'later' params at sample 'switchAt' (and to 'last' at 'switch2', if > 0).
static std::vector<float> runSwitch(sg::Params first, sg::Params later, std::vector<float> in, int switchAt,
                                    sg::Params last = {}, int switch2 = -1) {
  sg::Engine e; e.prepare(SR, 512); e.setParams(first);
  auto r = in;
  for (size_t i = 0; i < in.size(); i += 480) {
    if ((int)i == switchAt) e.setParams(later);
    if ((int)i == switch2) e.setParams(last);
    const int n = int(std::min<size_t>(480, in.size() - i));
    e.process(in.data() + i, r.data() + i, n);
  }
  return in;
}
static sg::Params freezeBase() { sg::Params p; p.mix = 1; p.feedback = 0.3f; p.pitchA = 12; return p; }

TEST_CASE("freeze sustains the shimmer") {
  auto in = sine(220, SR, 32 * 48000); std::fill(in.begin() + 48000, in.end(), 0.0f);
  auto on = freezeBase(); on.freeze = true;
  auto out = runSwitch(freezeBase(), on, in, 43200);
  const float early = rms(slice(out, 2 * 48000, 4 * 48000)), late = rms(slice(out, 30 * 48000, 32 * 48000));
  CHECK(early > 0.01f);
  CHECK(std::abs(db(late) - db(early)) < 3.0f);
}

TEST_CASE("freeze ignores new input") {
  auto in = sine(220, SR, 8 * 48000);
  auto loud = sine(1500, SR, 8 * 48000);
  for (int i = 3 * 48000; i < 8 * 48000; ++i) in[i] = loud[i];
  std::fill(in.begin() + 48000, in.begin() + 3 * 48000, 0.0f);
  auto on = freezeBase(); on.freeze = true; on.pitchA = 0; on.reverse = false;
  auto first = freezeBase(); first.pitchA = 0; first.reverse = false;
  auto out = runSwitch(first, on, in, 43200);
  auto tail = slice(out, 4 * 48000, 8 * 48000);
  CHECK(goertzelPower(tail, 1500, SR) < 0.001f * goertzelPower(tail, 220, SR));
}

TEST_CASE("releasing freeze lets the loop decay") {
  auto in = sine(220, SR, 16 * 48000); std::fill(in.begin() + 48000, in.end(), 0.0f);
  auto on = freezeBase(); on.freeze = true;
  auto out = runSwitch(freezeBase(), on, in, 43200, freezeBase(), 5 * 48000);
  const float frozen = rms(slice(out, 3 * 48000, 5 * 48000)), after = rms(slice(out, 10 * 48000, 12 * 48000));
  CHECK(db(after) < db(frozen) - 40.0f);
}

TEST_CASE("vintage off is bit-identical") {
  sg::Params p; p.mix = 1;
  auto a = runStereo(p, noise(48000)).first;
  sg::Vintage v; v.prepare(SR);
  for (float x : a) { (void)v.process(0, x, 0.0f); }
  auto b = runStereo(p, noise(48000)).first;
  CHECK(a == b);
  sg::Vintage v2; v2.prepare(SR);
  for (float x : a) REQUIRE(v2.process(0, x, 0.0f) == x);
}

TEST_CASE("vintage rolls off the top end") {
  sg::Params p; p.reverse = false; p.pitchA = 0; p.feedback = 0; p.mix = 1;
  auto clean = slice(runStereo(p, noise(96000)).first, 9600, 96000);
  p.vintage = true;
  auto old = slice(runStereo(p, noise(96000)).first, 9600, 96000);
  const float drop = db(std::sqrt(bandPower(clean, SR, {13000, 15000, 17000}))) - db(std::sqrt(bandPower(old, SR, {13000, 15000, 17000})));
  CHECK(drop >= 20.0f);
}
