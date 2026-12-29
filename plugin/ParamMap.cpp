#include "ParamMap.h"
#include <cmath>
#include <iterator>

namespace sg {
namespace {
using K = ParamKind;
// Order must match EParams.
const ParamSpec kSpecs[kNumParams] = {
  {"Splice",      K::Double,  10, 2000,   250, 1,   "ms", 2},
  {"Delay",       K::Double,   0, 2000,     0, 1,   "ms", 2},
  {"Splice Sync", K::Enum,     0, kNumNoteValues - 1, 0, 1, "", 1},
  {"Delay Sync",  K::Enum,     0, kNumNoteValues - 1, 0, 1, "", 1},
  {"Reverse",     K::Bool,     0, 1,        1, 1,   "", 1},
  {"Pitch A",     K::Double, -24, 24,      12, 1,   "st", 1},
  {"Pitch B",     K::Double, -24, 24,       7, 1,   "st", 1},
  {"Blend",       K::Percent,  0, 100,      0, 0.1, "%", 1},
  {"Feedback",    K::Percent,  0, 100,     40, 0.1, "%", 1},
  {"Smear",       K::Percent,  0, 100,      0, 0.1, "%", 1},
  {"Swirl",       K::Percent,  0, 100,      0, 0.1, "%", 1},
  {"Stutter",     K::Percent,  0, 100,      0, 0.1, "%", 1},
  {"Bloom",       K::Double,   0, 2000,     0, 1,   "ms", 1},
  {"Width",       K::Percent,  0, 100,     70, 0.1, "%", 1},
  {"Freeze",      K::Bool,     0, 1,        0, 1,   "", 1},
  {"Mix",         K::Percent,  0, 100,     50, 0.1, "%", 1},
  {"Low Cut",     K::Double,  20, 2000,    20, 1,   "Hz", 3},
  {"High Cut",    K::Double, 1000, 20000, 20000, 1, "Hz", 3},
  {"Gate",        K::Double, -80, 0,      -80, 0.5, "dB", 1},
  {"Duck",        K::Percent,  0, 100,      0, 0.1, "%", 1},
  {"Vintage",     K::Bool,     0, 1,        0, 1,   "", 1},
  {"Output",      K::Double, -24, 12,       0, 0.1, "dB", 1},
};
const char* const kNoteNames[kNumNoteValues] = {
  "Off", "1/64", "1/32T", "1/32", "1/16T", "1/32D", "1/16", "1/8T", "1/16D",
  "1/8", "1/4T", "1/8D", "1/4", "1/2T", "1/4D", "1/2", "1/2D", "1 bar"};

NoteValue note(double v) {
  int i = int(v + 0.5);
  i = i < 0 ? 0 : (i >= kNumNoteValues ? kNumNoteValues - 1 : i);
  return NoteValue(i);
}
}

const ParamSpec& paramSpec(int index) { return kSpecs[index]; }
const char* const* noteValueNames() { return kNoteNames; }

std::array<double, kNumParams> defaultValues() {
  std::array<double, kNumParams> v{};
  for (int i = 0; i < kNumParams; ++i) v[i] = kSpecs[i].def;
  return v;
}

Params paramsFromValues(const std::array<double, kNumParams>& v) { return paramsFromValues(v, Params{}); }

Params paramsFromValues(const std::array<double, kNumParams>& in, const Params& previous) {
  // Hosts can send NaN/Inf: any non-finite value keeps the previous setting (NaN would read as "off").
  std::array<double, kNumParams> v = in;
  const double prevSwitch[kNumParams] = {0, 0, double(previous.spliceSync), double(previous.delaySync),
                                         previous.reverse ? 1.0 : 0.0};
  for (int i : {kSpliceSync, kDelaySync, kReverse}) if (!std::isfinite(v[i])) v[i] = prevSwitch[i];
  if (!std::isfinite(v[kFreeze])) v[kFreeze] = previous.freeze ? 1.0 : 0.0;
  if (!std::isfinite(v[kVintage])) v[kVintage] = previous.vintage ? 1.0 : 0.0;
  auto pct = [&](int i) { return float(v[i] * 0.01); };
  auto f = [&](int i) { return float(v[i]); };
  auto on = [&](int i) { return v[i] >= 0.5; };
  Params p;
  p.spliceMs = f(kSplice); p.delayMs = f(kDelay);
  p.spliceSync = note(v[kSpliceSync]); p.delaySync = note(v[kDelaySync]);
  p.reverse = on(kReverse);
  p.pitchA = f(kPitchA); p.pitchB = f(kPitchB); p.blend = pct(kBlend);
  p.feedback = pct(kFeedback); p.smear = pct(kSmear); p.swirl = pct(kSwirl); p.stutter = pct(kStutter);
  p.bloomMs = f(kBloom); p.width = pct(kWidth); p.freeze = on(kFreeze); p.mix = pct(kMix);
  p.lowCutHz = f(kLowCut); p.highCutHz = f(kHighCut); p.gateDb = f(kGate); p.duck = pct(kDuck);
  p.vintage = on(kVintage); p.outputDb = f(kOutput);
  float* now[] = {&p.spliceMs, &p.delayMs, &p.pitchA, &p.pitchB, &p.blend, &p.feedback, &p.smear, &p.swirl,
                  &p.stutter, &p.bloomMs, &p.width, &p.mix, &p.lowCutHz, &p.highCutHz, &p.gateDb, &p.duck, &p.outputDb};
  const float* was[] = {&previous.spliceMs, &previous.delayMs, &previous.pitchA, &previous.pitchB, &previous.blend,
                        &previous.feedback, &previous.smear, &previous.swirl, &previous.stutter, &previous.bloomMs,
                        &previous.width, &previous.mix, &previous.lowCutHz, &previous.highCutHz, &previous.gateDb,
                        &previous.duck, &previous.outputDb};
  for (size_t i = 0; i < std::size(now); ++i) if (!std::isfinite(*now[i])) *now[i] = *was[i];
  return p;
}
}

