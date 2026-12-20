// sg_render --in <wav|tone:pluck|tone:chord|tone:drums> --preset <json> --out <wav> [--bpm 120] [--seed 1] [--tail-sec 6] [--freeze-at SEC]
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include "PresetJson.h"
#include "ToneGen.h"
#include "Wav.h"
#include "sg/Engine.h"

int main(int argc, char** argv) {
  std::string in, preset, out; double bpm = 120, tail = 6, freezeAt = -1; unsigned seed = 1;
  for (int i = 1; i + 1 < argc; i += 2) {
    const std::string k = argv[i], v = argv[i + 1];
    if (k == "--in") in = v; else if (k == "--preset") preset = v; else if (k == "--out") out = v;
    else if (k == "--bpm") bpm = std::stod(v); else if (k == "--seed") seed = unsigned(std::stoul(v));
    else if (k == "--tail-sec") tail = std::stod(v);
    else if (k == "--freeze-at") freezeAt = std::stod(v);
    else { std::fprintf(stderr, "unknown option %s\n", k.c_str()); return 2; }
  }
  if (in.empty() || preset.empty() || out.empty()) {
    std::fprintf(stderr, "usage: sg_render --in <wav|tone:NAME> --preset <json> --out <wav> [--bpm N] [--seed N] [--tail-sec N] [--freeze-at SEC]\n");
    return 2;
  }
  try {
    sg::Audio a = in.rfind("tone:", 0) == 0 ? sg::makeTone(in.substr(5)) : sg::readWav(in);
    std::ifstream f(preset); if (!f) throw std::runtime_error("cannot open preset: " + preset);
    const sg::Params p = sg::paramsFromJson(nlohmann::json::parse(f));
    sg::Params frozen = p; frozen.freeze = true;
    const size_t freezeSample = freezeAt >= 0 ? size_t(freezeAt * a.sampleRate) : SIZE_MAX;
    const size_t tailN = size_t(tail * a.sampleRate);
    a.left.resize(a.left.size() + tailN, 0.0f); a.right.resize(a.right.size() + tailN, 0.0f);
    sg::Engine e; e.prepare(a.sampleRate, 512); e.setTempo(bpm); e.setSeed(seed); e.setParams(p);
    for (size_t i = 0; i < a.left.size(); i += 512) {
      if (i <= freezeSample && freezeSample < i + 512) e.setParams(frozen);
      const int n = int(std::min<size_t>(512, a.left.size() - i));
      e.process(a.left.data() + i, a.right.data() + i, n);
    }
    float pk = 0;
    for (size_t i = 0; i < a.left.size(); ++i) {
      if (!std::isfinite(a.left[i]) || !std::isfinite(a.right[i])) { std::fprintf(stderr, "NaN/Inf in output\n"); return 3; }
      pk = std::max({pk, std::abs(a.left[i]), std::abs(a.right[i])});
    }
    sg::writeWav24(out, a);
    std::printf("%s: peak %.1f dBFS\n", out.c_str(), 20.0 * std::log10(std::max(pk, 1e-9f)));
    return pk > 1.0f ? 4 : 0;
  } catch (const std::exception& ex) {
    std::fprintf(stderr, "error: %s\n", ex.what()); return 1;
  }
}
