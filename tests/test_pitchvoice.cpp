#include <doctest/doctest.h>
#include "RingBuffer.h"
#include "PitchVoice.h"
#include "TestSignals.h"
#include <cmath>

using namespace sgt;
static constexpr float SR = 48000.0f;

static std::vector<float> runVoice(const std::vector<float>& in, float spliceMs, float semis, bool reverse) {
  sg::RingBuffer rb; rb.allocate(1, (int)(SR * 12));
  sg::PitchVoice v; v.prepare(SR);
  std::vector<float> out(in.size());
  const float splice = spliceMs * 0.001f * SR;
  for (size_t i = 0; i < in.size(); ++i) {
    rb.write(0, in[i]); rb.advance();
    out[i] = v.process(rb, 0, splice, semis, reverse);
  }
  return out;
}

TEST_CASE("pitch +12 doubles frequency") {
  auto out = runVoice(sine(220, SR, 96000), 100, 12, false);
  CHECK(dominantFreq(slice(out, 24000, 72000), SR) == doctest::Approx(440).epsilon(0.01));
}

TEST_CASE("pitch -12 halves frequency") {
  auto out = runVoice(sine(220, SR, 96000), 100, -12, false);
  CHECK(dominantFreq(slice(out, 24000, 72000), SR) == doctest::Approx(110).epsilon(0.01));
}

// A rising chirp burst must come back as a falling chirp when Reverse is on.
static float bestCorr(const std::vector<float>& out, const std::vector<float>& tpl) {
  float best = 0; double e = 0; for (float x : tpl) e += x * x;
  for (size_t off = 0; off + tpl.size() < out.size(); off += 4) {
    double c = 0, eo = 0;
    for (size_t k = 0; k < tpl.size(); ++k) { c += out[off + k] * tpl[k]; eo += out[off + k] * out[off + k]; }
    if (eo > 1e-9) best = std::max(best, float(std::abs(c) / std::sqrt(e * eo)));
  }
  return best;
}
TEST_CASE("pitch 0 reverse plays a chirp backwards") {
  const int len = (int)(0.02f * SR);
  std::vector<float> chirp(len);
  double ph = 0;
  for (int i = 0; i < len; ++i) { double f = 200 + 1800.0 * i / len; ph += 2 * std::numbers::pi * f / SR; chirp[i] = 0.5f * (float)std::sin(ph); }
  std::vector<float> in(48000, 0.0f); std::copy(chirp.begin(), chirp.end(), in.begin() + 100);
  auto out = runVoice(in, 100, 0, true);
  std::vector<float> rev(chirp.rbegin(), chirp.rend());
  float cRev = bestCorr(out, rev), cFwd = bestCorr(out, chirp);
  CHECK(cRev > 0.8f);
  CHECK(cRev > cFwd + 0.2f);
}

TEST_CASE("no clicks across splice sizes and pitches") {
  auto in = sine(220, SR, 4 * 48000);
  for (float splice : {10.0f, 50.0f, 250.0f, 2000.0f})
    for (float semis : {-24.0f, 0.0f, 7.0f, 24.0f})
      for (bool rev : {false, true}) {
        auto out = runVoice(in, splice, semis, rev);
        CAPTURE(splice); CAPTURE(semis); CAPTURE(rev);
        CHECK(maxJump(slice(out, 1000, (int)out.size())) < 0.1f);
        CHECK_FALSE(hasNaN(out));
      }
}
