#include <doctest/doctest.h>
#include "Envelope.h"
#include "EngineRun.h"
#include "TestSignals.h"
using namespace sgt;
static constexpr float SR = 48000.0f;

static sg::Params plain() {
  sg::Params p; p.reverse = false; p.pitchA = 0; p.spliceMs = 100; p.feedback = 0; p.mix = 1; return p;
}

TEST_CASE("gate blocks quiet input") {
  auto p = plain(); p.gateDb = -40;
  auto out = runStereo(p, sine(220, SR, 48000, 0.001f)).first; // -60 dBFS
  CHECK(db(rms(slice(out, 4800, 48000))) < -90.0f);
}

TEST_CASE("gate passes loud input") {
  auto p = plain(); p.gateDb = -40;
  auto out = runStereo(p, sine(220, SR, 48000, 0.5f)).first;
  CHECK(db(rms(slice(out, 4800, 48000))) > -20.0f);
}

TEST_CASE("duck lowers wet while playing") {
  auto p = plain(); p.duck = 1; p.delayMs = 200; p.feedback = 0.7f;
  auto in = sine(220, SR, 96000); std::fill(in.begin() + 48000, in.end(), 0.0f);
  auto out = runStereo(p, in).first;
  const float during = rms(slice(out, 24000, 48000)), after = rms(slice(out, 62400, 76800));
  CHECK(db(after) - db(during) >= 12.0f);
}

TEST_CASE("bloom swells the wet signal after an onset") {
  auto p = plain(); p.bloomMs = 1000;
  auto in = sine(220, SR, 96000); std::fill(in.begin(), in.begin() + 9600, 0.0f);
  auto out = runStereo(p, in).first;
  const float early = rms(slice(out, 9600, 14400)), late = rms(slice(out, 52800, 57600));
  CHECK(early < 0.2f * late);
}

TEST_CASE("bloom onset does not re-trigger on legato playing") {
  sg::Envelope env; env.prepare(SR);
  int onsets = 0;
  for (int i = 0; i < 2 * 48000; ++i) {
    const bool on = (i % 4800) < 3840; // 80 ms notes every 100 ms
    const float x = on ? 0.5f * std::abs(std::sin(2.0f * 3.14159265f * 220.0f * i / SR)) : 0.0f;
    env.process(x);
    if (env.onset()) ++onsets;
  }
  CHECK(onsets == 1);
}

TEST_CASE("onset re-arms after a real pause") {
  sg::Envelope env; env.prepare(SR);
  int onsets = 0;
  for (int i = 0; i < 2 * 48000; ++i) {
    const bool on = (i % 48000) < 9600; // 200 ms notes, 800 ms rests
    const float x = on ? 0.5f * std::abs(std::sin(2.0f * 3.14159265f * 220.0f * i / SR)) : 0.0f;
    env.process(x);
    if (env.onset()) ++onsets;
  }
  CHECK(onsets == 2);
}
