#pragma once
#include <nlohmann/json.hpp>
#include "sg/Params.h"
namespace sg {
// Keys are the Params field names. Missing keys keep defaults; unknown keys are ignored.
// NoteValue strings: "off","1/64","1/32T",...,"1/2D","1bar". Bad strings throw std::invalid_argument.
Params paramsFromJson(const nlohmann::json&);
nlohmann::json paramsToJson(const Params&);
}
