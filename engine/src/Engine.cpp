#include "sg/Engine.h"
#include "Smoother.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#if defined(__SSE__) || defined(_M_X64) || defined(__x86_64__)
#include <xmmintrin.h>
#define SG_HAS_SSE 1
#endif

namespace sg {
namespace {
struct DenormalGuard {
#ifdef SG_HAS_SSE
  unsigned int old;
  DenormalGuard() : old(_mm_getcsr()) { _mm_setcsr(old | 0x8040); } // FTZ | DAZ
  ~DenormalGuard() { _mm_setcsr(old); }
#endif
};
float dbToGain(float db) { return std::pow(10.0f, db / 20.0f); }
}

struct Engine::Impl {
  double sr = 48000; int maxBlock = 512;
  Params p;
  Smoother mix, out;
  void resetSmoothers() {
    mix.reset((float)sr, 20.0f, p.mix);
    out.reset((float)sr, 20.0f, dbToGain(p.outputDb));
  }
};

Engine::Engine() : impl(std::make_unique<Impl>()) {}
Engine::~Engine() = default;

void Engine::prepare(double sampleRate, int maxBlock) {
  impl->sr = sampleRate; impl->maxBlock = std::max(1, maxBlock);
  reset();
}
void Engine::reset() { impl->resetSmoothers(); }

void Engine::setParams(const Params& p) {
  impl->p = p;
  impl->mix.setTarget(std::clamp(p.mix, 0.0f, 1.0f));
  impl->out.setTarget(dbToGain(std::clamp(p.outputDb, -24.0f, 12.0f)));
}
void Engine::setTempo(double) {}
void Engine::setSeed(uint32_t) {}

void Engine::process(float* left, float* right, int n) {
  DenormalGuard guard;
  auto& s = *impl;
  constexpr float halfPi = std::numbers::pi_v<float> * 0.5f;
  for (int i = 0; i < n; ++i) {
    const float dryL = left[i], dryR = right[i];
    const float wetL = 0.0f, wetR = 0.0f;
    const float m = s.mix.next(), g = s.out.next();
    const float dg = std::cos(m * halfPi), wg = std::sin(m * halfPi);
    const float oL = (dryL * dg + wetL * wg) * g;
    const float oR = (dryR * dg + wetR * wg) * g;
    left[i] = oL;
    if (right != left) right[i] = oR;
  }
}
}
