#pragma once
// Where each parameter sits in the plain control panel.
// Slots 0..14: main panel, 3 rows x 5, left-to-right then top-to-bottom.
// Slot 15: Freeze (title strip). Slots 16..21: utility strip.
#include "ParamMap.h"
#include <array>

namespace sg {
constexpr int kMainRows = 3, kMainCols = 5, kMainSlots = kMainRows * kMainCols;
constexpr int kFreezeSlot = kMainSlots, kUtilityFirst = kMainSlots + 1, kUtilitySlots = kNumParams - kUtilityFirst;
constexpr std::array<int, kNumParams> kLayoutOrder = {
  kSplice, kDelay, kSpliceSync, kDelaySync, kReverse,
  kPitchA, kPitchB, kBlend, kFeedback, kSmear,
  kSwirl, kStutter, kBloom, kWidth, kMix,
  kFreeze,
  kLowCut, kHighCut, kGate, kDuck, kVintage, kOutput};
}
