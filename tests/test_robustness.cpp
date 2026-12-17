#include <doctest/doctest.h>
#include <random>
#include "EngineRun.h"
#include "TestSignals.h"
#include "ToneGen.h"
using namespace sgt;
static constexpr float SR = 48000.0f;

static sg::Params busy() {
  sg::Params p; p.pitchA = 12; p.pitchB = 7; p.blend = 0.4f; p.feedback = 0.6f; p.smear = 0.4f; p.swirl = 0.5f;
  p.stutter = 0.5f; p.bloomMs = 300; p.duck = 0.3f; p.gateDb = -50; p.delayMs = 120; p.vintage = true; p.mix = 0.6f;
  return p;
}

TEST_CASE("block size independence") {
  const auto tone = sg::makeTone("pluck").left;
  const auto ref = runStereo(busy(), tone, {}, SR, 64, 7);
  for (int block : {1, 512, 4096}) {
    const auto o = runStereo(busy(), tone, {}, SR, block, 7);
    float worst = 0;
    for (size_t i = 0; i < tone.size(); ++i) worst = std::max({worst, std::abs(o.first[i] - ref.first[i]), std::abs(o.second[i] - ref.second[i])});
    CAPTURE(block);
    CHECK(worst < 1e-5f);
  }
}

TEST_CASE("sample rate change clears state") {
  for (double sr2 : {44100.0, 96000.0, 192000.0}) {
    sg::Engine e; e.prepare(48000, 512); e.setParams(busy());
    auto l = noise(2 * 48000), r = l;
    e.process(l.data(), r.data(), (int)l.size());
    e.prepare(sr2, 512); e.setParams(busy());
    auto sl = silence(int(sr2 * 0.1)), sr = sl;
    e.process(sl.data(), sr.data(), (int)sl.size());
    CAPTURE(sr2);
    CHECK(peak(sl) == 0.0f); CHECK(peak(sr) == 0.0f);
  }
}

TEST_CASE("every parameter at its extreme stays bounded") {
  sg::Params p; p.spliceMs = 10; p.pitchA = 24; p.pitchB = -24; p.blend = 0.5f; p.feedback = 1; p.smear = 1; p.stutter = 1;
  p.swirl = 1; p.freeze = false; p.vintage = true; p.width = 1; p.mix = 1; p.outputDb = 12; p.bloomMs = 2000; p.delayMs = 2000;
  auto in = noise(60 * 48000);
  for (size_t i = 0; i < in.size(); ++i) if ((i / 48000) % 5 != 0) in[i] = 0.0f; // 1 s bursts every 5 s
  for (bool frz : {false, true}) {
    p.freeze = frz;
    auto [l, r] = runStereo(p, in);
    CAPTURE(frz);
    CHECK_FALSE(hasNaN(l)); CHECK_FALSE(hasNaN(r));
    CHECK(peak(l) <= 4.0f); CHECK(peak(r) <= 4.0f);
  }
}

TEST_CASE("random parameter sweep never produces NaN") {
  std::mt19937 g(42); std::uniform_real_distribution<float> u(0, 1);
  sg::Engine e; e.prepare(SR, 512); e.setTempo(97);
  auto in = noise(48000);
  float pk = 0; bool nan = false;
  for (int k = 0; k < 200; ++k) {
    sg::Params p; p.spliceMs = 10 + u(g) * 1990; p.delayMs = u(g) * 2000; p.reverse = u(g) > 0.5f;
    p.pitchA = -24 + 48 * u(g); p.pitchB = -24 + 48 * u(g); p.blend = u(g); p.feedback = u(g); p.smear = u(g);
    p.swirl = u(g); p.stutter = u(g); p.bloomMs = 2000 * u(g); p.width = u(g); p.freeze = u(g) > 0.8f; p.mix = u(g);
    p.lowCutHz = 20 + 1980 * u(g); p.highCutHz = 1000 + 19000 * u(g); p.gateDb = -80 + 80 * u(g); p.duck = u(g);
    p.vintage = u(g) > 0.5f; p.outputDb = -24 + 36 * u(g);
    p.spliceSync = u(g) > 0.7f ? sg::NoteValue(1 + int(u(g) * 16)) : sg::NoteValue::Off;
    auto l = in, r = in;
    for (int i = 0; i < 48000; i += 256) {
      if (i == 24064) e.setParams(p); // change mid-stream
      e.process(l.data() + i, r.data() + i, std::min(256, 48000 - i));
    }
    nan = nan || hasNaN(l) || hasNaN(r);
    pk = std::max({pk, peak(l), peak(r)});
  }
  CHECK_FALSE(nan);
  CHECK(pk <= 4.0f * 3.99f); // +12 dB output gain allowed on top of the 4.0 bound
}
