#pragma once
#include <vector>
namespace sg {
// Smear: 8 series Schroeder allpasses per channel, crossfaded with the dry signal by amount.
class Diffuser {
public:
  void prepare(double sampleRate);
  void reset();
  float process(int ch, float x, float amount);
private:
  struct Stage { std::vector<float> buf; int pos = 0; };
  Stage stages[2][8];
};
}
