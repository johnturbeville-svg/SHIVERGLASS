#include "PresetJson.h"
#include <array>
#include <stdexcept>
#include <utility>
namespace sg {
namespace {
constexpr std::array<std::pair<NoteValue, const char*>, 18> kNotes{{
  {NoteValue::Off, "off"}, {NoteValue::N1_64, "1/64"}, {NoteValue::N1_32T, "1/32T"}, {NoteValue::N1_32, "1/32"},
  {NoteValue::N1_16T, "1/16T"}, {NoteValue::N1_32D, "1/32D"}, {NoteValue::N1_16, "1/16"}, {NoteValue::N1_8T, "1/8T"},
  {NoteValue::N1_16D, "1/16D"}, {NoteValue::N1_8, "1/8"}, {NoteValue::N1_4T, "1/4T"}, {NoteValue::N1_8D, "1/8D"},
  {NoteValue::N1_4, "1/4"}, {NoteValue::N1_2T, "1/2T"}, {NoteValue::N1_4D, "1/4D"}, {NoteValue::N1_2, "1/2"},
  {NoteValue::N1_2D, "1/2D"}, {NoteValue::Bar1, "1bar"}}};
NoteValue noteFrom(const std::string& s) {
  for (auto& [v, name] : kNotes) if (s == name) return v;
  throw std::invalid_argument("unknown note value: " + s);
}
const char* noteName(NoteValue v) { for (auto& [k, name] : kNotes) if (k == v) return name; return "off"; }
template <class T> void get(const nlohmann::json& j, const char* key, T& out) { if (j.contains(key)) out = j.at(key).get<T>(); }
}

#define SG_PARAM_FIELDS(X) X(spliceMs) X(delayMs) X(reverse) X(pitchA) X(pitchB) X(blend) X(feedback) X(smear) \
  X(swirl) X(stutter) X(bloomMs) X(width) X(freeze) X(mix) X(lowCutHz) X(highCutHz) X(gateDb) X(duck) X(vintage) X(outputDb)

Params paramsFromJson(const nlohmann::json& j) {
  Params p;
#define X(f) get(j, #f, p.f);
  SG_PARAM_FIELDS(X)
#undef X
  if (j.contains("spliceSync")) p.spliceSync = noteFrom(j.at("spliceSync").get<std::string>());
  if (j.contains("delaySync")) p.delaySync = noteFrom(j.at("delaySync").get<std::string>());
  return p;
}

nlohmann::json paramsToJson(const Params& p) {
  nlohmann::json j;
#define X(f) j[#f] = p.f;
  SG_PARAM_FIELDS(X)
#undef X
  j["spliceSync"] = noteName(p.spliceSync);
  j["delaySync"] = noteName(p.delaySync);
  return j;
}
}
