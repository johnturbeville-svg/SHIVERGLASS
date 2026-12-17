#pragma once
#include <string>
#include "Wav.h"
namespace sg {
// "pluck": Karplus-Strong guitar-ish notes, 8 s. "chord": three sustained saw notes. "drums": kick/snare/hat at 120 BPM.
Audio makeTone(const std::string& name, unsigned sampleRate = 48000); // throws std::invalid_argument
}
