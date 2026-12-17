#include "sg/Engine.h"
#include "Smoother.h"
#include "RingBuffer.h"
#include "PitchVoice.h"
#include "DelayLine.h"
#include "Svf.h"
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
constexpr float kMaxSpliceMs = 2000.0f, kMaxDelayMs = 2000.0f, kMaxRatio = 4.0f; // +24 st
}

struct Engine::Impl {
  double sr = 48000; int maxBlock = 512;
  Params p; bool fresh = true;
  Smoother mix, out, splice, delay, pitchA, feedback, lowCut, highCut;
  RingBuffer buffer;
  PitchVoice voiceA[2];
  DelayLine delayLine;
  Svf hp[2], lp[2];
  float loopOut[2] = {0, 0};

  void allocate() {
    const int reach = int(sr * kMaxSpliceMs * 0.001 * (1.0 + kMaxRatio));
    for (auto& v : voiceA) v.prepare(sr);
    buffer.allocate(2, reach + voiceA[0].alignReach() + 16);
    delayLine.allocate(2, int(sr * kMaxDelayMs * 0.001) + 4);
    for (int c = 0; c < 2; ++c) { hp[c].prepare(sr); lp[c].prepare(sr); }
  }
  void clearState() {
    buffer.clear(); delayLine.clear();
    for (int c = 0; c < 2; ++c) { voiceA[c].reset(); hp[c].reset(); lp[c].reset(); loopOut[c] = 0; }
    const float s = float(sr);
    mix.reset(s, 20, p.mix); out.reset(s, 20, dbToGain(p.outputDb));
    splice.reset(s, 100, p.spliceMs); delay.reset(s, 100, p.delayMs);
    pitchA.reset(s, 20, p.pitchA); feedback.reset(s, 20, p.feedback);
    lowCut.reset(s, 20, p.lowCutHz); highCut.reset(s, 20, p.highCutHz);
    fresh = true;
  }
};

Engine::Engine() : impl(std::make_unique<Impl>()) {}
Engine::~Engine() = default;

void Engine::prepare(double sampleRate, int maxBlock) {
  impl->sr = sampleRate; impl->maxBlock = std::max(1, maxBlock);
  impl->allocate();
  reset();
}
void Engine::reset() { impl->clearState(); }

void Engine::setParams(const Params& in) {
  auto& s = *impl;
  Params p = in;
  p.mix = std::clamp(p.mix, 0.0f, 1.0f);
  p.outputDb = std::clamp(p.outputDb, -24.0f, 12.0f);
  p.spliceMs = std::clamp(p.spliceMs, 10.0f, kMaxSpliceMs);
  p.delayMs = std::clamp(p.delayMs, 0.0f, kMaxDelayMs);
  p.pitchA = std::clamp(p.pitchA, -24.0f, 24.0f);
  p.pitchB = std::clamp(p.pitchB, -24.0f, 24.0f);
  p.feedback = std::clamp(p.feedback, 0.0f, 1.0f);
  p.lowCutHz = std::clamp(p.lowCutHz, 20.0f, 2000.0f);
  p.highCutHz = std::clamp(p.highCutHz, 1000.0f, 20000.0f);
  s.p = p;
  const float targets[] = {p.mix, dbToGain(p.outputDb), p.spliceMs, p.delayMs, p.pitchA, p.feedback, p.lowCutHz, p.highCutHz};
  Smoother* sm[] = {&s.mix, &s.out, &s.splice, &s.delay, &s.pitchA, &s.feedback, &s.lowCut, &s.highCut};
  for (int i = 0; i < 8; ++i) { if (s.fresh) sm[i]->snap(targets[i]); else sm[i]->setTarget(targets[i]); }
  s.fresh = false;
}
void Engine::setTempo(double) {}
void Engine::setSeed(uint32_t) {}

void Engine::process(float* left, float* right, int n) {
  DenormalGuard guard;
  auto& s = *impl;
  constexpr float halfPi = std::numbers::pi_v<float> * 0.5f;
  const float msToSamples = float(s.sr) * 0.001f;
  for (int i = 0; i < n; ++i) {
    const float dry[2] = {left[i], right[i]};
    const float m = s.mix.next(), g = s.out.next();
    const float spliceS = s.splice.next() * msToSamples, delayS = s.delay.next() * msToSamples;
    const float semis = s.pitchA.next(), fb = s.feedback.next();
    const float lc = s.lowCut.next(), hc = s.highCut.next();
    float wet[2];
    for (int c = 0; c < 2; ++c) s.buffer.write(c, dry[c] + std::tanh(fb * s.loopOut[c]));
    s.buffer.advance();
    for (int c = 0; c < 2; ++c) {
      float v = s.voiceA[c].process(s.buffer, c, spliceS, semis, s.p.reverse);
      v = s.delayLine.process(c, v, delayS);
      v = s.hp[c].highpass(v, lc);
      v = s.lp[c].lowpass(v, hc);
      s.loopOut[c] = v;
      wet[c] = v;
    }
    const float dg = std::cos(m * halfPi), wg = std::sin(m * halfPi);
    left[i] = (dry[0] * dg + wet[0] * wg) * g;
    if (right != left) right[i] = (dry[1] * dg + wet[1] * wg) * g;
  }
}
}
