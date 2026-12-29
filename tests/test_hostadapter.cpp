#include <doctest/doctest.h>
#include "HostAdapter.h"
#include "TestSignals.h"
#include <cmath>
#include <vector>

using namespace sg;

namespace {
std::pair<std::vector<float>, std::vector<float>> engineRun(const Params& p, const std::vector<float>& in, int block) {
  Engine e; e.prepare(48000, block); e.setTempo(120); e.setSeed(1); e.setParams(p);
  auto l = in, r = in;
  for (size_t i = 0; i < l.size(); i += block) e.process(l.data() + i, r.data() + i, int(std::min<size_t>(block, l.size() - i)));
  return {l, r};
}
void adapterInit(HostAdapter& a, const Params& p, int maxBlock) {
  a.prepare(48000, maxBlock); a.setTempo(120); a.engine().setSeed(1); a.setParams(p);
}
}

TEST_CASE("adapter equals engine") {
  Params p; p.feedback = 0.6f;
  const auto src = sgt::sine(440.0f, 48000.0f, 48000 / 2 + 77);
  const auto [refL, refR] = engineRun(p, src, 256);
  HostAdapter a; adapterInit(a, p, 256);
  std::vector<double> l(src.begin(), src.end()), r = l, oL(l.size()), oR(l.size());
  for (size_t i = 0; i < l.size(); i += 2048) {
    const int n = int(std::min<size_t>(2048, l.size() - i));
    double* in[2] = {l.data() + i, r.data() + i}; double* out[2] = {oL.data() + i, oR.data() + i};
    a.process(in, 2, out, 2, n);
  }
  double md = 0;
  for (size_t i = 0; i < l.size(); ++i) md = std::max({md, std::fabs(oL[i] - refL[i]), std::fabs(oR[i] - refR[i])});
  CHECK(md < 1e-6);
}

TEST_CASE("mono in stereo out") {
  Params p; p.width = 0;
  const auto src = sgt::sine(440.0f, 48000.0f, 24000);
  HostAdapter a; adapterInit(a, p, 512);
  std::vector<double> in(src.begin(), src.end()), oL(in.size()), oR(in.size());
  for (size_t i = 0; i < in.size(); i += 512) {
    const int n = int(std::min<size_t>(512, in.size() - i));
    double* ins[1] = {in.data() + i}; double* outs[2] = {oL.data() + i, oR.data() + i};
    a.process(ins, 1, outs, 2, n);
  }
  double eL = 0, eR = 0, md = 0; bool finite = true;
  for (size_t i = 0; i < in.size(); ++i) {
    finite &= std::isfinite(oL[i]) && std::isfinite(oR[i]);
    eL += oL[i] * oL[i]; eR += oR[i] * oR[i]; md = std::max(md, std::fabs(oL[i] - oR[i]));
  }
  CHECK(finite); CHECK(eL > 1.0); CHECK(eR > 1.0); CHECK(md < 1e-6);
}

TEST_CASE("mono in mono out") {
  Params p;
  const auto src = sgt::sine(440.0f, 48000.0f, 24000);
  const auto [refL, refR] = engineRun(p, src, 512);
  HostAdapter a; adapterInit(a, p, 512);
  std::vector<double> in(src.begin(), src.end()), out(in.size());
  for (size_t i = 0; i < in.size(); i += 512) {
    const int n = int(std::min<size_t>(512, in.size() - i));
    double* ins[1] = {in.data() + i}; double* outs[1] = {out.data() + i};
    a.process(ins, 1, outs, 1, n);
  }
  double md = 0;
  for (size_t i = 0; i < in.size(); ++i) md = std::max(md, std::fabs(out[i] - 0.5 * (double(refL[i]) + refR[i])));
  CHECK(md < 1e-6);
}

TEST_CASE("zero frames is a no-op") {
  HostAdapter a; adapterInit(a, Params{}, 512);
  double x = 0.25, y = 0.75; double* in[2] = {&x, &y}; double* out[2] = {&x, &y};
  a.process(in, 2, out, 2, 0);
  CHECK(x == 0.25); CHECK(y == 0.75);
}

#include <atomic>
#include <cstdlib>
#include <new>
namespace { std::atomic<bool> gCountAllocs{false}; std::atomic<int> gAllocs{0}; }
void* operator new(std::size_t n) {
  if (gCountAllocs) ++gAllocs;
  if (void* p = std::malloc(n ? n : 1)) return p;
  throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

TEST_CASE("re-prepare at the same rate and block size does not allocate") {
  // Hosts call OnReset from setProcessing, possibly on the audio thread: no allocation allowed there.
  HostAdapter a; adapterInit(a, Params{}, 512);
  gAllocs = 0; gCountAllocs = true;
  a.prepare(48000, 512);
  a.prepare(48000, 256);   // smaller block fits the existing scratch
  gCountAllocs = false;
  CHECK(gAllocs.load() == 0);
}

TEST_CASE("re-prepare clears the echo tail") {
  HostAdapter a; adapterInit(a, Params{}, 512);
  std::vector<double> l(512, 0.5), r(512, 0.5);
  double* io[2] = {l.data(), r.data()};
  for (int k = 0; k < 40; ++k) { std::fill(l.begin(), l.end(), 0.5); std::fill(r.begin(), r.end(), 0.5); a.process(io, 2, io, 2, 512); }
  a.prepare(48000, 512);
  std::fill(l.begin(), l.end(), 0.0); std::fill(r.begin(), r.end(), 0.0);
  a.process(io, 2, io, 2, 512);
  double e = 0; for (double x : l) e += x * x;
  CHECK(e < 1e-12);
}

TEST_CASE("resume after bypass clears old echoes and fades in from dry") {
  HostAdapter a; adapterInit(a, Params{}, 512);
  std::vector<double> l(512), r(512);
  double* io[2] = {l.data(), r.data()};
  for (int k = 0; k < 40; ++k) { std::fill(l.begin(), l.end(), 0.5); std::fill(r.begin(), r.end(), 0.5); a.process(io, 2, io, 2, 512); }
  a.resume();
  // Silence in: no stale echoes may come back.
  std::fill(l.begin(), l.end(), 0.0); std::fill(r.begin(), r.end(), 0.0);
  a.process(io, 2, io, 2, 512);
  double e = 0; for (double x : l) e += x * x;
  CHECK(e < 1e-12);
  // Signal in right after a resume: the first samples equal the dry input (matching bypass pass-through).
  a.resume();
  const auto src = sgt::sine(440.0f, 48000.0f, 512);
  for (int i = 0; i < 512; ++i) l[i] = r[i] = src[i];
  a.process(io, 2, io, 2, 512);
  CHECK(std::fabs(l[1] - src[1]) < 1e-3);
  CHECK(std::fabs(r[1] - src[1]) < 1e-3);
}
