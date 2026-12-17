#pragma once
namespace sg {
enum class NoteValue { Off, N1_64, N1_32T, N1_32, N1_16T, N1_32D, N1_16, N1_8T, N1_16D,
                       N1_8, N1_4T, N1_8D, N1_4, N1_2T, N1_4D, N1_2, N1_2D, Bar1 };
struct Params {
  float spliceMs = 250, delayMs = 0;
  NoteValue spliceSync = NoteValue::Off, delaySync = NoteValue::Off;
  bool  reverse = true;
  float pitchA = 12, pitchB = 7, blend = 0;   // blend 0 = all A, 1 = all B
  float feedback = 0.4f, smear = 0, swirl = 0, stutter = 0, bloomMs = 0, width = 0.7f;
  bool  freeze = false;
  float mix = 0.5f, lowCutHz = 20, highCutHz = 20000, gateDb = -80, duck = 0;
  bool  vintage = false;
  float outputDb = 0;
};
}
