#include <doctest/doctest.h>
#include "sg/Engine.h"
#include "TestSignals.h"
#include <cmath>
#include <vector>

TEST_CASE("process before prepare is safe") {
  sg::Engine e;
  e.setParams({});
  auto l = sgt::sine(440.0f, 48000.0f, 512);
  auto r = l;
  e.process(l.data(), r.data(), 512);
  for (size_t i = 0; i < l.size(); ++i) { CHECK(std::isfinite(l[i])); CHECK(std::isfinite(r[i])); }
}

TEST_CASE("non-finite parameters are ignored") {
  sg::Params good; good.mix = 0.3f;
  sg::Params bad = good;
  bad.mix = NAN; bad.spliceMs = INFINITY; bad.feedback = NAN;
  auto src = sgt::sine(330.0f, 48000.0f, 48000);
  auto run = [&](bool sendBad) {
    sg::Engine e; e.prepare(48000, 512); e.setSeed(1); e.setParams(good);
    auto l = src, r = src;
    for (size_t i = 0; i < l.size(); i += 512) {
      if (sendBad && i == 4096) e.setParams(bad);
      e.process(l.data() + i, r.data() + i, int(std::min<size_t>(512, l.size() - i)));
    }
    return l;
  };
  auto a = run(false), b = run(true);
  bool finite = true; float maxDiff = 0;
  for (size_t i = 0; i < a.size(); ++i) { finite &= std::isfinite(b[i]); maxDiff = std::max(maxDiff, std::fabs(a[i] - b[i])); }
  CHECK(finite);
  CHECK(maxDiff < 1e-6f);
}

TEST_CASE("a non-finite input sample does not poison later output") {
  sg::Params p; p.feedback = 0.8f;
  sg::Engine e; e.prepare(48000, 512); e.setParams(p);
  auto l = sgt::sine(440.0f, 48000.0f, 48000), r = l;
  l[1000] = NAN; r[2000] = INFINITY;
  for (size_t i = 0; i < l.size(); i += 512) e.process(l.data() + i, r.data() + i, int(std::min<size_t>(512, l.size() - i)));
  bool finite = true; double energy = 0;
  for (size_t i = 24000; i < l.size(); ++i) { finite &= std::isfinite(l[i]) && std::isfinite(r[i]); energy += double(l[i]) * l[i]; }
  CHECK(finite);
  CHECK(energy > 1.0);
}
