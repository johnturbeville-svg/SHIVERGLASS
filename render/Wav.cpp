#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"
#include "Wav.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace sg {
Audio readWav(const std::string& path) {
  unsigned ch = 0, sr = 0; drwav_uint64 frames = 0;
  float* d = drwav_open_file_and_read_pcm_frames_f32(path.c_str(), &ch, &sr, &frames, nullptr);
  if (!d) throw std::runtime_error("cannot read WAV: " + path);
  Audio a; a.sampleRate = sr; a.left.resize(frames); a.right.resize(frames);
  for (drwav_uint64 i = 0; i < frames; ++i) {
    a.left[i] = d[i * ch];
    a.right[i] = ch > 1 ? d[i * ch + 1] : d[i * ch];
  }
  drwav_free(d, nullptr);
  return a;
}
void writeWav24(const std::string& path, const Audio& a) {
  drwav_data_format fmt{}; fmt.container = drwav_container_riff; fmt.format = DR_WAVE_FORMAT_PCM;
  fmt.channels = 2; fmt.sampleRate = a.sampleRate; fmt.bitsPerSample = 24;
  drwav w;
  if (!drwav_init_file_write(&w, path.c_str(), &fmt, nullptr)) throw std::runtime_error("cannot write WAV: " + path);
  std::vector<unsigned char> bytes(a.left.size() * 6);
  for (size_t i = 0; i < a.left.size(); ++i)
    for (int c = 0; c < 2; ++c) {
      const float x = std::clamp(c ? a.right[i] : a.left[i], -1.0f, 1.0f);
      const int v = int(std::lrint(x * 8388607.0f));
      unsigned char* b = &bytes[i * 6 + c * 3];
      b[0] = v & 0xff; b[1] = (v >> 8) & 0xff; b[2] = (v >> 16) & 0xff;
    }
  drwav_write_pcm_frames(&w, a.left.size(), bytes.data());
  drwav_uninit(&w);
}
}
