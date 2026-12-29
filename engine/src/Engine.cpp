#include "sg/Engine.h"
#include "Smoother.h"
#include "RingBuffer.h"
#include "PitchVoice.h"
#include "DelayLine.h"
#include "Svf.h"
#include "Diffuser.h"
#include "Envelope.h"
#include "Swirl.h"
#include "Stutter.h"
#include "Vintage.h"
#include "Sync.h"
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
constexpr double kFreezeLoopSec = 2.0;
constexpr float kMaxSpliceMs = 2000.0f, kMaxDelayMs = 2000.0f, kMaxRatio = 4.0f; // +24 st
}

struct Engine::Impl {
  double sr = 48000; int maxBlock = 512;
  Params p; bool fresh = true; double bpm = 120;
  float spliceTarget() const { return p.spliceSync != NoteValue::Off ? std::max(10.0f, noteToMs(p.spliceSync, bpm)) : p.spliceMs; }
  float delayTarget() const { return p.delaySync != NoteValue::Off ? noteToMs(p.delaySync, bpm) : p.delayMs; }
  Smoother mix, out, splice, delay, pitchA, pitchB, blend, width, feedback, smear, swirl, stutter, lowCut, highCut, freezeAmt, vintageAmt;
  RingBuffer buffer;
  PitchVoice voiceA[2], voiceB[2];
  DelayLine delayLine;
  Svf hp[2], lp[2];
  Diffuser diffuser;
  Envelope envelope;
  Swirl swirlLfo;
  Stutter stutterer;
  Vintage vintage;
  int freezeLoop = 96000;
  float gateGain = 1, gateAtt = 0, gateRel = 0; int gateHold = 0, gateHoldSamples = 0;
  float duckEnv = 0, duckAtt = 0, duckRel = 0;
  double bloomPos = 1e12;
  float bloomGain = 1, bloomFall = 0.001f;
  float gateLin = 0;
  // Cached trig: recomputed only when the smoothed value moves.
  float lastMix = -1, dg = 1, wg = 0;
  float lastBl = -1, lastWd = -1, gA = 1, gB = 0, cA = 1, sA2 = 1, cB = 1, sB2 = 1;
  float loopOut[2] = {0, 0};

  void allocate() {
    const int reach = int(sr * kMaxSpliceMs * 0.001 * (1.0 + kMaxRatio));
    for (auto& v : voiceA) v.prepare(sr);
    for (auto& v : voiceB) v.prepare(sr, 0.25); // offset so A and B don't search on the same sample
    buffer.allocate(2, reach + voiceA[0].alignReach() + 16);
    delayLine.allocate(2, int(sr * kMaxDelayMs * 0.001) + 4, int(0.050 * sr)); // 50 ms tap crossfade
    for (int c = 0; c < 2; ++c) { hp[c].prepare(sr); lp[c].prepare(sr); }
    diffuser.prepare(sr);
    envelope.prepare(sr);
    swirlLfo.prepare(sr);
    stutterer.prepare(sr, int(sr * kMaxSpliceMs * 0.001) + 4);
    vintage.prepare(sr);
    freezeLoop = int(sr * kFreezeLoopSec);
    gateAtt = std::exp(-1.0f / float(0.001 * sr)); gateRel = std::exp(-1.0f / float(0.020 * sr));
    gateHoldSamples = int(0.050 * sr);
    bloomFall = float(1.0 / (0.005 * sr)); // old tail fades out over 5 ms on a new onset
    duckAtt = std::exp(-1.0f / float(0.001 * sr)); duckRel = std::exp(-1.0f / float(0.200 * sr));
  }
  void clearState() {
    buffer.clear(); delayLine.clear(); diffuser.reset(); envelope.reset(); swirlLfo.reset(); stutterer.reset(); vintage.reset();
    gateGain = p.gateDb > -80.0f ? 0.0f : 1.0f; gateHold = 0; duckEnv = 0; bloomPos = 1e12;
    for (int c = 0; c < 2; ++c) { voiceA[c].reset(); voiceB[c].reset(); hp[c].reset(); lp[c].reset(); loopOut[c] = 0; }
    const float s = float(sr);
    mix.reset(s, 20, p.mix); out.reset(s, 20, dbToGain(p.outputDb));
    splice.reset(s, 100, spliceTarget()); delay.reset(s, 100, delayTarget());
    pitchA.reset(s, 20, p.pitchA); pitchB.reset(s, 20, p.pitchB);
    blend.reset(s, 20, p.blend); width.reset(s, 20, p.width); feedback.reset(s, 20, p.feedback); smear.reset(s, 20, p.smear); swirl.reset(s, 20, p.swirl); stutter.reset(s, 20, p.stutter);
    freezeAmt.reset(s, 50, p.freeze ? 1.0f : 0.0f); vintageAmt.reset(s, 20, p.vintage ? 1.0f : 0.0f);
    lowCut.reset(s, 20, p.lowCutHz); highCut.reset(s, 20, p.highCutHz);
    delayLine.jumpTo(delayTarget() * float(sr) * 0.001f);
    bloomGain = 1;
    fresh = true;
  }
};

Engine::Engine() : impl(std::make_unique<Impl>()) { prepare(48000.0, 512); }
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
  // Hosts can send NaN/Inf; keep the last accepted value for any non-finite field.
  float* nf[] = {&p.spliceMs, &p.delayMs, &p.pitchA, &p.pitchB, &p.blend, &p.feedback, &p.smear, &p.swirl,
                 &p.stutter, &p.bloomMs, &p.width, &p.mix, &p.lowCutHz, &p.highCutHz, &p.gateDb, &p.duck, &p.outputDb};
  const float* old[] = {&s.p.spliceMs, &s.p.delayMs, &s.p.pitchA, &s.p.pitchB, &s.p.blend, &s.p.feedback, &s.p.smear, &s.p.swirl,
                        &s.p.stutter, &s.p.bloomMs, &s.p.width, &s.p.mix, &s.p.lowCutHz, &s.p.highCutHz, &s.p.gateDb, &s.p.duck, &s.p.outputDb};
  for (size_t i = 0; i < std::size(nf); ++i) if (!std::isfinite(*nf[i])) *nf[i] = *old[i];
  p.mix = std::clamp(p.mix, 0.0f, 1.0f);
  p.outputDb = std::clamp(p.outputDb, -24.0f, 12.0f);
  p.spliceMs = std::clamp(p.spliceMs, 10.0f, kMaxSpliceMs);
  p.delayMs = std::clamp(p.delayMs, 0.0f, kMaxDelayMs);
  p.pitchA = std::clamp(p.pitchA, -24.0f, 24.0f);
  p.pitchB = std::clamp(p.pitchB, -24.0f, 24.0f);
  p.feedback = std::clamp(p.feedback, 0.0f, 1.0f);
  p.blend = std::clamp(p.blend, 0.0f, 1.0f);
  p.smear = std::clamp(p.smear, 0.0f, 1.0f);
  p.swirl = std::clamp(p.swirl, 0.0f, 1.0f);
  p.stutter = std::clamp(p.stutter, 0.0f, 1.0f);
  p.gateDb = std::clamp(p.gateDb, -80.0f, 0.0f);
  p.duck = std::clamp(p.duck, 0.0f, 1.0f);
  p.bloomMs = std::clamp(p.bloomMs, 0.0f, 2000.0f);
  if (s.fresh) s.gateGain = p.gateDb > -80.0f ? 0.0f : 1.0f;
  s.gateLin = std::pow(10.0f, p.gateDb / 20.0f);
  p.width = std::clamp(p.width, 0.0f, 1.0f);
  p.lowCutHz = std::clamp(p.lowCutHz, 20.0f, 2000.0f);
  p.highCutHz = std::clamp(p.highCutHz, 1000.0f, 20000.0f);
  s.p = p;
  const float targets[] = {p.mix, dbToGain(p.outputDb), s.spliceTarget(), s.delayTarget(), p.pitchA, p.pitchB, p.blend, p.width, p.feedback, p.smear, p.swirl, p.stutter, p.lowCutHz, p.highCutHz, p.freeze ? 1.0f : 0.0f, p.vintage ? 1.0f : 0.0f};
  Smoother* sm[] = {&s.mix, &s.out, &s.splice, &s.delay, &s.pitchA, &s.pitchB, &s.blend, &s.width, &s.feedback, &s.smear, &s.swirl, &s.stutter, &s.lowCut, &s.highCut, &s.freezeAmt, &s.vintageAmt};
  for (size_t i = 0; i < std::size(sm); ++i) { if (s.fresh) sm[i]->snap(targets[i]); else sm[i]->setTarget(targets[i]); }
  if (s.fresh) s.delayLine.jumpTo(s.delayTarget() * float(s.sr) * 0.001f);
  s.fresh = false;
}
void Engine::setTempo(double bpm) {
  auto& s = *impl;
  s.bpm = bpm > 0.0 ? bpm : 120.0;
  if (s.fresh) { s.splice.snap(s.spliceTarget()); s.delay.snap(s.delayTarget()); s.delayLine.jumpTo(s.delayTarget() * float(s.sr) * 0.001f); }
  else { s.splice.setTarget(s.spliceTarget()); s.delay.setTarget(s.delayTarget()); }
}
void Engine::setSeed(uint32_t seed) { impl->stutterer.setSeed(seed); }

void Engine::process(float* left, float* right, int n) {
  DenormalGuard guard;
  auto& s = *impl;
  constexpr float halfPi = std::numbers::pi_v<float> * 0.5f;
  const float msToSamples = float(s.sr) * 0.001f;
  for (int i = 0; i < n; ++i) {
    // A single NaN/Inf from upstream would circulate in the feedback loop forever: treat it as silence.
    const float dry[2] = {std::isfinite(left[i]) ? left[i] : 0.0f, std::isfinite(right[i]) ? right[i] : 0.0f};
    const float m = s.mix.next(), g = s.out.next();
    const float spliceS = s.splice.next() * msToSamples, delayS = s.delayTarget() * msToSamples;
    const float semisA = s.pitchA.next(), semisB = s.pitchB.next(), fb = s.feedback.next();
    const float bl = s.blend.next(), wd = s.width.next(), sm = s.smear.next();
    const auto sw = s.swirlLfo.next(s.swirl.next());
    const float wobble = sw.centsOffset * 0.01f;
    const float stutterProb = s.stutter.next(), frz = s.freezeAmt.next(), vin = s.vintageAmt.next();
    const float lc = s.lowCut.next(), hc = s.highCut.next();
    float wet[2];
    // Shared detector: drives Gate, Duck and Bloom.
    const float level = std::max(std::abs(dry[0]), std::abs(dry[1]));
    const float env = s.envelope.process(level);
    if (s.envelope.onset()) s.bloomPos = 0;
    float gateTarget = 1.0f;
    if (s.p.gateDb > -80.0f) {
      if (env > s.gateLin) s.gateHold = s.gateHoldSamples;
      else if (s.gateHold > 0) --s.gateHold;
      gateTarget = s.gateHold > 0 ? 1.0f : 0.0f;
    }
    s.gateGain = gateTarget + (gateTarget > s.gateGain ? s.gateAtt : s.gateRel) * (s.gateGain - gateTarget);
    s.duckEnv = level + (level > s.duckEnv ? s.duckAtt : s.duckRel) * (s.duckEnv - level);
    const float duckGain = 1.0f - s.p.duck * std::clamp(s.duckEnv * 4.0f, 0.0f, 1.0f);
    const double bloomLen = double(s.p.bloomMs) * msToSamples;
    const float bloomTarget = bloomLen <= 0.0 ? 1.0f : float(std::min(1.0, s.bloomPos / bloomLen));
    s.bloomGain = std::max(bloomTarget, s.bloomGain - s.bloomFall);
    const float bloomGain = s.bloomGain;
    s.bloomPos += 1.0;
    // Freeze crossfades the buffer input from live audio to a copy of itself 2 s ago, so the last
    // 2 s circulate unchanged (steady pitch, no build-up) while the voices keep reading them.
    for (int c = 0; c < 2; ++c) {
      const float live = dry[c] * s.gateGain + std::tanh(fb * s.loopOut[c]);
      const float in = frz > 0.0f ? live + frz * (s.buffer.readHermite(c, s.freezeLoop - 1) - live) : live;
      s.buffer.write(c, in);
    }
    s.buffer.advance();
    // Voices. Width adds a small right-channel splice offset for decorrelation.
    float va[2], vb[2];
    for (int c = 0; c < 2; ++c) {
      const float sp = c ? spliceS * (1.0f + 0.03f * wd) : spliceS;
      va[c] = s.voiceA[c].process(s.buffer, c, sp, semisA + wobble, s.p.reverse);
      vb[c] = bl > 0.0f ? s.voiceB[c].process(s.buffer, c, sp, semisB - wobble, s.p.reverse) : 0.0f;
    }
    // Equal-power blend; width scales each voice's side signal and spreads A left / B right
    // in proportion to how much both voices are present (spread = width * sin(blend*pi)).
    if (bl != s.lastBl || wd != s.lastWd) {
      s.lastBl = bl; s.lastWd = wd;
      s.gA = std::cos(bl * halfPi); s.gB = std::sin(bl * halfPi);
      const float spread = wd * std::sin(bl * 2.0f * halfPi);
      const float thA = halfPi * 0.5f * (1.0f - spread), thB = halfPi * 0.5f * (1.0f + spread);
      constexpr float sqrt2 = 1.41421356f;
      s.cA = sqrt2 * std::cos(thA); s.sA2 = sqrt2 * std::sin(thA); s.cB = sqrt2 * std::cos(thB); s.sB2 = sqrt2 * std::sin(thB);
    }
    const float gA = s.gA, gB = s.gB;
    const float mA = 0.5f * (va[0] + va[1]), sA = 0.5f * (va[0] - va[1]) * wd;
    const float mB = 0.5f * (vb[0] + vb[1]), sB = 0.5f * (vb[0] - vb[1]) * wd;
    const float mixed[2] = {
      gA * (mA + sA) * s.cA + gB * (mB + sB) * s.cB,
      gA * (mA - sA) * s.sA2 + gB * (mB - sB) * s.sB2};
    for (int c = 0; c < 2; ++c) {
      float v = s.delayLine.process(c, mixed[c], delayS);
      v = s.stutterer.process(c, v, spliceS, stutterProb);
      v = s.diffuser.process(c, v, sm);
      v = s.hp[c].highpass(v, lc);
      v = s.lp[c].lowpass(v, hc);
      s.loopOut[c] = v;
      wet[c] = s.vintage.process(c, v * duckGain * bloomGain, vin) * (c ? sw.panR : sw.panL);
    }
    if (m != s.lastMix) { s.lastMix = m; s.dg = std::cos(m * halfPi); s.wg = std::sin(m * halfPi); }
    const float dg = s.dg, wg = s.wg;
    left[i] = (dry[0] * dg + wet[0] * wg) * g;
    if (right != left) right[i] = (dry[1] * dg + wet[1] * wg) * g;
  }
}
}
