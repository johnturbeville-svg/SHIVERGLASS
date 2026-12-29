#include "HostAdapter.h"
#include <algorithm>

namespace sg {
void HostAdapter::prepare(double sampleRate, int maxBlock) {
  maxBlock = std::max(1, maxBlock);
  // Same rate and the block still fits: clear state only. Hosts may call this on the audio thread.
  if (sampleRate == sampleRate_ && maxBlock <= maxBlock_) { engine_.reset(); return; }
  sampleRate_ = sampleRate;
  maxBlock_ = maxBlock;
  for (auto* v : {&l_, &r_, &dryL_, &dryR_}) v->assign(size_t(maxBlock_), 0.0f);
  fadeLen_ = std::max(1, int(sampleRate * 0.010));   // 10 ms
  fadePos_ = fadeLen_;
  engine_.prepare(sampleRate, maxBlock_);
}

void HostAdapter::resume() {
  engine_.reset();
  fadePos_ = 0;
}

void HostAdapter::process(double* const* in, int nIn, double* const* out, int nOut, int nFrames) {
  if (maxBlock_ == 0) prepare(48000.0, 512);  // host skipped reset: fall back (allocates once)
  const double* inR = nIn > 1 ? in[1] : in[0];
  for (int start = 0; start < nFrames; start += maxBlock_) {
    const int n = std::min(maxBlock_, nFrames - start);
    for (int i = 0; i < n; ++i) { l_[i] = dryL_[i] = float(in[0][start + i]); r_[i] = dryR_[i] = float(inR[start + i]); }
    engine_.process(l_.data(), r_.data(), n);
    for (int i = 0; i < n && fadePos_ < fadeLen_; ++i, ++fadePos_) {
      const float g = float(fadePos_) / float(fadeLen_);
      l_[i] = dryL_[i] + g * (l_[i] - dryL_[i]);
      r_[i] = dryR_[i] + g * (r_[i] - dryR_[i]);
    }
    if (nOut > 1) {
      for (int i = 0; i < n; ++i) { out[0][start + i] = l_[i]; out[1][start + i] = r_[i]; }
    } else {
      for (int i = 0; i < n; ++i) out[0][start + i] = 0.5 * (double(l_[i]) + double(r_[i]));
    }
  }
}
}
