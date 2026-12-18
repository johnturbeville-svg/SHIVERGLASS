#include "Swirl.h"
#include <cmath>
#include <numbers>
namespace sg {
void Swirl::prepare(double s) { sr = s; reset(); }
void Swirl::reset() { phase = 0; }
Swirl::Out Swirl::next(float amount) {
  constexpr double twoPi = 2.0 * std::numbers::pi, quarterPi = std::numbers::pi / 4.0;
  phase += (0.1 + 0.9 * amount) / sr;
  if (phase >= 1.0) phase -= 1.0;
  const double lfo = std::sin(twoPi * phase);
  const double angle = quarterPi + 0.8 * amount * quarterPi * lfo; // 0.8 keeps it from going fully silent on one side
  const double k = std::sqrt(2.0);
  return {float(k * std::cos(angle)), float(k * std::sin(angle)),
          float(15.0 * amount * std::cos(twoPi * phase))};
}
}
