#include "Envelope.h"
#include <cmath>
namespace sg {
namespace { constexpr float kOnsetThresh = 0.01f; } // -40 dBFS
void Envelope::prepare(double sr) {
  att = std::exp(-1.0f / float(0.001 * sr));
  rel = std::exp(-1.0f / float(0.080 * sr));
  rearmSamples = int(0.150 * sr);
  reset();
}
void Envelope::reset() { env = 0; quietSamples = rearmSamples; above = false; onsetFlag = false; }
float Envelope::process(float x) {
  env = x > env ? x + att * (env - x) : x + rel * (env - x);
  onsetFlag = false;
  if (env >= kOnsetThresh) {
    if (!above && quietSamples >= rearmSamples) onsetFlag = true;
    above = true; quietSamples = 0;
  } else {
    above = false; ++quietSamples;
  }
  return env;
}
}
