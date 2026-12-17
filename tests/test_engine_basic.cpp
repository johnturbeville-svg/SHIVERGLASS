#include <doctest/doctest.h>
#include "sg/Engine.h"
#include "Smoother.h"
#include "TestSignals.h"

using namespace sgt;
static constexpr float SR = 48000.0f;

TEST_CASE("mix 0 is identity") {
  sg::Engine e; e.prepare(SR, 512);
  sg::Params p; p.mix = 0; e.setParams(p);
  auto in = sine(440, SR, 48000); auto l = in, r = in;
  e.process(l.data(), r.data(), (int)l.size());
  for (int i = 2400; i < 48000; ++i) { REQUIRE(l[i] == doctest::Approx(in[i]).epsilon(1e-5)); }
}

TEST_CASE("output gain +6 dB doubles level") {
  sg::Engine e; e.prepare(SR, 512);
  sg::Params p; p.mix = 0; p.outputDb = 6.0206f; e.setParams(p);
  auto in = sine(440, SR, 48000); auto l = in, r = in;
  e.process(l.data(), r.data(), (int)l.size());
  CHECK(rms(slice(l, 4800, 48000)) == doctest::Approx(2.0f * rms(slice(in, 4800, 48000))).epsilon(1e-3));
}

TEST_CASE("silence in gives silence out") {
  sg::Engine e; e.prepare(SR, 512); e.setParams(sg::Params{});
  auto l = silence(96000), r = l;
  e.process(l.data(), r.data(), (int)l.size());
  CHECK(peak(l) == 0.0f); CHECK(peak(r) == 0.0f);
}

TEST_CASE("mono aliasing gives finite output") {
  sg::Engine e; e.prepare(SR, 512); e.setParams(sg::Params{});
  auto buf = sine(220, SR, 48000);
  e.process(buf.data(), buf.data(), (int)buf.size());
  CHECK_FALSE(hasNaN(buf));
}

TEST_CASE("smoother reaches target") {
  sg::Smoother s; s.reset(SR, 20.0f, 0.0f); s.setTarget(1.0f);
  float v = 0; for (int i = 0; i < 4800; ++i) v = s.next();
  CHECK(v > 0.99f);
}
