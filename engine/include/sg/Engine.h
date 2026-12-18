#pragma once
#include <cstdint>
#include <memory>
#include "sg/Params.h"
namespace sg {
class Engine {
public:
  Engine(); ~Engine();
  void prepare(double sampleRate, int maxBlock);
  void reset();
  void setParams(const Params&);
  void setTempo(double bpm);
  void setSeed(uint32_t);
  void process(float* left, float* right, int numSamples);
private:
  struct Impl; std::unique_ptr<Impl> impl;
};
}
