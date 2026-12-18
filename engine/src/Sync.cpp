#include "Sync.h"
#include <algorithm>
namespace sg {
float noteToMs(NoteValue v, double bpm) {
  if (bpm <= 0.0) bpm = 120.0;
  const double q = 60000.0 / bpm;
  constexpr double T = 2.0 / 3.0, D = 1.5;
  double ms = 0;
  switch (v) {
    case NoteValue::Off: return 0.0f;
    case NoteValue::N1_64: ms = q / 16; break;
    case NoteValue::N1_32T: ms = q / 8 * T; break;
    case NoteValue::N1_32: ms = q / 8; break;
    case NoteValue::N1_16T: ms = q / 4 * T; break;
    case NoteValue::N1_32D: ms = q / 8 * D; break;
    case NoteValue::N1_16: ms = q / 4; break;
    case NoteValue::N1_8T: ms = q / 2 * T; break;
    case NoteValue::N1_16D: ms = q / 4 * D; break;
    case NoteValue::N1_8: ms = q / 2; break;
    case NoteValue::N1_4T: ms = q * T; break;
    case NoteValue::N1_8D: ms = q / 2 * D; break;
    case NoteValue::N1_4: ms = q; break;
    case NoteValue::N1_2T: ms = q * 2 * T; break;
    case NoteValue::N1_4D: ms = q * D; break;
    case NoteValue::N1_2: ms = q * 2; break;
    case NoteValue::N1_2D: ms = q * 2 * D; break;
    case NoteValue::Bar1: ms = q * 4; break;
  }
  return float(std::min(ms, 2000.0));
}
}
