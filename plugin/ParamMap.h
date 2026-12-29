#pragma once
// The 22 host parameters and their mapping to sg::Params. No plugin framework here,
// so it can be unit-tested and is the single source of ranges and defaults.
#include "sg/Params.h"
#include <array>

namespace sg {
enum EParams { kSplice, kDelay, kSpliceSync, kDelaySync, kReverse, kPitchA, kPitchB, kBlend, kFeedback,
               kSmear, kSwirl, kStutter, kBloom, kWidth, kFreeze, kMix,
               kLowCut, kHighCut, kGate, kDuck, kVintage, kOutput, kNumParams };
enum class ParamKind { Double, Percent, Enum, Bool };
struct ParamSpec { const char* name; ParamKind kind; double min, max, def, step; const char* unit; double shapeExp; };

constexpr int kNumNoteValues = 18;
const ParamSpec& paramSpec(int index);
const char* const* noteValueNames();
std::array<double, kNumParams> defaultValues();
Params paramsFromValues(const std::array<double, kNumParams>& v);
Params paramsFromValues(const std::array<double, kNumParams>& v, const Params& previous);
}
