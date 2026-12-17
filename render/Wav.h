#pragma once
#include <string>
#include <vector>
namespace sg {
struct Audio { std::vector<float> left, right; unsigned sampleRate = 48000; };
Audio readWav(const std::string& path);                 // throws std::runtime_error
void writeWav24(const std::string& path, const Audio&); // stereo, 24-bit PCM
}
