#include "Diffuser.h"
#include <algorithm>
namespace sg {
namespace { constexpr float kDelaysMs[8] = {4.77f, 3.59f, 12.73f, 9.31f, 17.1f, 23.3f, 29.9f, 37.1f}; }

void Diffuser::prepare(double sr) {
  for (int c = 0; c < 2; ++c)
    for (int k = 0; k < 8; ++k) {
      const double ms = kDelaysMs[k] * (c ? 1.07 : 1.0);
      stages[c][k].buf.assign(std::max<size_t>(1, size_t(ms * 0.001 * sr)), 0.0f);
      stages[c][k].pos = 0;
    }
}
void Diffuser::reset() {
  for (auto& ch : stages) for (auto& st : ch) { std::fill(st.buf.begin(), st.buf.end(), 0.0f); st.pos = 0; }
}

// The chain always runs so its state stays warm; amount crossfades dry -> diffused and raises g.
// Changing the stage count with amount would click, so all 8 stages are always used.
float Diffuser::process(int ch, float x, float amount) {
  const float g = 0.5f + 0.2f * amount;
  float y = x;
  for (auto& st : stages[ch]) {
    const float z = st.buf[st.pos];
    const float w = y - g * z;
    st.buf[st.pos] = w;
    if (++st.pos >= (int)st.buf.size()) st.pos = 0;
    y = z + g * w;
  }
  if (amount <= 0.0f) return x;
  return x + amount * (y - x);
}
}
