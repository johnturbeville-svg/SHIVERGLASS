#pragma once
#include "sg/Params.h"
namespace sg {
// Note length in ms at the given tempo. T = x2/3, D = x1.5. Capped at 2000 ms; bpm <= 0 means 120.
float noteToMs(NoteValue v, double bpm);
}
