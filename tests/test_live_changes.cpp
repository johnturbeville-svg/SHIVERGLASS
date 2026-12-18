// Parameter changes while audio runs must not click, zipper or chirp (final review findings).
#include <doctest/doctest.h>
#include "PitchVoice.h"
#include "EngineRun.h"
#include "TestSignals.h"
using namespace sgt;
static constexpr float SR = 48000.0f;

// Runs the engine and switches to 'later' params at sample 'at'; returns left channel.
static std::vector<float> runChange(const sg::Params& first, const sg::Params& later, std::vector<float> in, int at) {
  sg::Engine e; e.prepare(SR, 512); e.setParams(first);
  auto r = in;
  for (size_t i = 0; i < in.size(); i += 256) {
    if ((int)i == at) e.setParams(later);
    e.process(in.data() + i, r.data() + i, int(std::min<size_t>(256, in.size() - i)));
  }
  return in;
}
static sg::Params voiceOnly() {
  sg::Params p; p.mix = 1; p.feedback = 0; p.width = 0; p.pitchA = 12; p.spliceMs = 250; return p;
}
static float jumpAround(const std::vector<float>& v, int at) { return maxJump(slice(v, at - 4800, at + 48000)); }

TEST_CASE("toggling reverse does not click") {
  auto a = voiceOnly(), b = a; b.reverse = !a.reverse;
  CHECK(jumpAround(runChange(a, b, sine(220, SR, 3 * 48000), 48128), 48128) < 0.1f);
}

TEST_CASE("splice jumps do not zipper") {
  for (float to : {1000.0f, 60.0f}) {
    auto a = voiceOnly(), b = a; b.spliceMs = to;
    CAPTURE(to);
    CHECK(jumpAround(runChange(a, b, sine(220, SR, 3 * 48000), 48128), 48128) < 0.1f);
  }
}

TEST_CASE("pitch changes do not chirp") {
  auto a = voiceOnly(), b = a; b.pitchA = 7;
  CHECK(jumpAround(runChange(a, b, sine(220, SR, 3 * 48000), 48128), 48128) < 0.1f);
}

TEST_CASE("sync switching on does not zipper") {
  auto a = voiceOnly(), b = a; b.spliceSync = sg::NoteValue::N1_16;
  CHECK(jumpAround(runChange(a, b, sine(220, SR, 3 * 48000), 48128), 48128) < 0.1f);
}

TEST_CASE("delay changes crossfade instead of varispeed") {
  auto a = voiceOnly(); a.pitchA = 0; a.reverse = false; a.delayMs = 300;
  auto b = a; b.delayMs = 1200;
  CHECK(jumpAround(runChange(a, b, sine(220, SR, 4 * 48000), 96000), 96000) < 0.1f);
}

TEST_CASE("swirl wobble does not grow with splice length") {
  // Pitch wobble at a 2 s splice must stay near the +-15 cent spec: 1000 Hz output within ~+-1%.
  for (float splice : {250.0f, 2000.0f}) {
    sg::Params p = voiceOnly(); p.reverse = false; p.spliceMs = splice; p.swirl = 1;
    auto out = runStereo(p, sine(500, SR, 12 * 48000)).first;
    float lo = 1e9f, hi = 0;
    for (int w = 4; w < 11; ++w) {
      const float f = dominantFreq(slice(out, w * 48000, w * 48000 + 24000), SR, 900, 1100);
      lo = std::min(lo, f); hi = std::max(hi, f);
    }
    CAPTURE(splice); CAPTURE(lo); CAPTURE(hi);
    CHECK(lo > 985.0f); CHECK(hi < 1015.0f);
  }
}

TEST_CASE("bloom onset fades the old tail instead of cutting it") {
  sg::Params p = voiceOnly(); p.pitchA = 0; p.reverse = false; p.feedback = 0.95f; p.delayMs = 300; p.bloomMs = 500;
  auto in = sine(220, SR, 2 * 48000);
  for (int i = 14400; i < 58560; ++i) in[i] = 0.0f; // note 0-0.3 s, rest, second note from 1.22 s
  auto out = runStereo(p, in).first;
  CHECK(maxJump(slice(out, 58560 - 480, 58560 + 1440)) < 0.1f);
}

TEST_CASE("slice alignment cost does not grow with sample rate") {
  sg::PitchVoice v48, v192; v48.prepare(48000); v192.prepare(192000);
  CHECK(v192.alignCostPerCall(500.0 * 192) <= 1.5 * v48.alignCostPerCall(500.0 * 48));
}
