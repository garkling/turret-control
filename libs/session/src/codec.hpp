#ifndef TURRET_SESSION_CODEC_HPP
#define TURRET_SESSION_CODEC_HPP

#include <session/record.hpp>

#include <nlohmann/json.hpp>

namespace session {

// keys stay in the order they are written, so the file reads well
using Json = nlohmann::ordered_json;

[[nodiscard]] Json encode(const Entry& entry);
[[nodiscard]] Entry decode(const Json& json);

}

#endif
