#include "codec.hpp"

#include <array>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

namespace session {

namespace {

constexpr std::array<std::pair<input::MouseButton, std::string_view>, 5> button_names{{
    {input::MouseButton::Left, "left"},
    {input::MouseButton::Right, "right"},
    {input::MouseButton::Middle, "middle"},
    {input::MouseButton::X1, "x1"},
    {input::MouseButton::X2, "x2"},
}};

constexpr std::array<std::pair<turret::ControlMode, std::string_view>, 2> mode_names{{
    {turret::ControlMode::Angle, "angle"},
    {turret::ControlMode::Rate, "rate"},
}};

constexpr std::array<std::pair<turret::LinkStatus, std::string_view>, 4> status_names{{
    {turret::LinkStatus::Disconnected, "disconnected"},
    {turret::LinkStatus::Connecting, "connecting"},
    {turret::LinkStatus::Ready, "ready"},
    {turret::LinkStatus::Fault, "fault"},
}};

template <typename E, std::size_t N>
std::string name_of(const E value, const std::array<std::pair<E, std::string_view>, N>& names) {
    for (const auto& [v, name] : names) {
        if (v == value) {
            return std::string(name);
        }
    }
    throw std::invalid_argument("value without a name");
}

template <typename E, std::size_t N>
E value_of(const Json& json, const std::array<std::pair<E, std::string_view>, N>& names) {
    const auto name = json.get<std::string>();
    for (const auto& [v, n] : names) {
        if (n == name) {
            return v;
        }
    }
    throw std::invalid_argument("unknown name '" + name + "'");
}

turret::Clock::time_point stamp(const std::chrono::microseconds t) {
    return turret::Clock::time_point{} + std::chrono::duration_cast<turret::Clock::duration>(t);
}

void put(Json& json, const turret::Capabilities& caps) {
    json["type"] = "caps";
    json["name"] = caps.name;
    json["firmware"] = caps.firmware;
    json["yaw_min"] = caps.limits.yaw_min_deg;
    json["yaw_max"] = caps.limits.yaw_max_deg;
    json["pitch_min"] = caps.limits.pitch_min_deg;
    json["pitch_max"] = caps.limits.pitch_max_deg;
    json["max_rate"] = caps.limits.max_rate_dps;
    json["max_burst"] = caps.limits.max_burst;
    json["accepts_angle"] = caps.accepts_angle;
    json["accepts_rate"] = caps.accepts_rate;
    json["reports_angle"] = caps.reports_angle;
    json["state_rate"] = caps.state_rate_hz;
}

void put(Json& json, const input::Event& event) {
    json["type"] = "event";
    json["device"] = event.device;
    std::visit(
        [&](const auto& data) {
            using T = std::decay_t<decltype(data)>;
            if constexpr (std::is_same_v<T, input::Move>) {
                json["move"] = {data.dx, data.dy};
            } else if constexpr (std::is_same_v<T, input::Button>) {
                json["button"] = name_of(data.button, button_names);
                json["pressed"] = data.pressed;
            } else {
                json["wheel"] = data.delta;
            }
        },
        event.data);
}

void put(Json& json, const ActiveRecord& active) {
    json["type"] = "active";
    json["on"] = active.on;
}

void put(Json& json, const core::Settings& settings) {
    json["type"] = "settings";
    json["cm_per_360"] = settings.cm_per_360;
    json["dpi"] = settings.dpi;
    json["pitch_scale"] = settings.pitch_scale;
    json["invert_pitch"] = settings.invert_pitch;
    json["max_accel"] = settings.max_accel_dps2;
    json["min_shot_interval_ms"] = settings.min_shot_interval.count();
    json["command_rate"] = settings.command_rate_hz;
}

void put(Json& json, const turret::Command& command) {
    json["type"] = "command";
    json["seq"] = command.seq;
    json["mode"] = name_of(command.mode, mode_names);
    json["yaw"] = command.yaw;
    json["pitch"] = command.pitch;
    json["fire"] = command.fire_count;
    json["enabled"] = command.enabled;
}

void put(Json& json, const turret::State& state) {
    json["type"] = "state";
    json["status"] = name_of(state.status, status_names);
    json["yaw"] = state.yaw_deg;
    json["pitch"] = state.pitch_deg;
    json["yaw_rate"] = state.yaw_rate_dps;
    json["pitch_rate"] = state.pitch_rate_dps;
    json["ack"] = state.last_ack_seq;
    json["shots"] = state.shots_fired;
    json["fault"] = state.fault;
}

turret::Capabilities get_caps(const Json& json) {
    turret::Capabilities caps;
    caps.name = json.at("name").get<std::string>();
    caps.firmware = json.at("firmware").get<std::string>();
    caps.limits.yaw_min_deg = json.at("yaw_min").get<double>();
    caps.limits.yaw_max_deg = json.at("yaw_max").get<double>();
    caps.limits.pitch_min_deg = json.at("pitch_min").get<double>();
    caps.limits.pitch_max_deg = json.at("pitch_max").get<double>();
    caps.limits.max_rate_dps = json.at("max_rate").get<double>();
    caps.limits.max_burst = json.at("max_burst").get<int>();
    caps.accepts_angle = json.at("accepts_angle").get<bool>();
    caps.accepts_rate = json.at("accepts_rate").get<bool>();
    caps.reports_angle = json.at("reports_angle").get<bool>();
    caps.state_rate_hz = json.at("state_rate").get<double>();
    return caps;
}

input::Event get_event(const Json& json, const std::chrono::microseconds t) {
    input::Event event;
    event.stamp = stamp(t);
    event.device = json.at("device").get<std::uint64_t>();
    if (json.contains("move")) {
        const Json& move = json.at("move");
        event.data = input::Move{move.at(0).get<std::int32_t>(), move.at(1).get<std::int32_t>()};
    } else if (json.contains("button")) {
        event.data = input::Button{value_of(json.at("button"), button_names), json.at("pressed").get<bool>()};
    } else if (json.contains("wheel")) {
        event.data = input::Wheel{json.at("wheel").get<std::int16_t>()};
    } else {
        throw std::invalid_argument("event without move, button or wheel");
    }
    return event;
}

core::Settings get_settings(const Json& json) {
    core::Settings settings;
    settings.cm_per_360 = json.at("cm_per_360").get<double>();
    settings.dpi = json.at("dpi").get<double>();
    settings.pitch_scale = json.at("pitch_scale").get<double>();
    settings.invert_pitch = json.at("invert_pitch").get<bool>();
    settings.max_accel_dps2 = json.at("max_accel").get<double>();
    settings.min_shot_interval = std::chrono::milliseconds(json.at("min_shot_interval_ms").get<std::int64_t>());
    settings.command_rate_hz = json.at("command_rate").get<double>();
    return settings;
}

turret::Command get_command(const Json& json, const std::chrono::microseconds t) {
    turret::Command command;
    command.seq = json.at("seq").get<std::uint32_t>();
    command.stamp = stamp(t);
    command.mode = value_of(json.at("mode"), mode_names);
    command.yaw = json.at("yaw").get<double>();
    command.pitch = json.at("pitch").get<double>();
    command.fire_count = json.at("fire").get<std::uint8_t>();
    command.enabled = json.at("enabled").get<bool>();
    return command;
}

turret::State get_state(const Json& json, const std::chrono::microseconds t) {
    turret::State state;
    state.stamp = stamp(t);
    state.status = value_of(json.at("status"), status_names);
    state.yaw_deg = json.at("yaw").get<double>();
    state.pitch_deg = json.at("pitch").get<double>();
    state.yaw_rate_dps = json.at("yaw_rate").get<double>();
    state.pitch_rate_dps = json.at("pitch_rate").get<double>();
    state.last_ack_seq = json.at("ack").get<std::uint32_t>();
    state.shots_fired = json.at("shots").get<std::uint32_t>();
    state.fault = json.at("fault").get<std::string>();
    return state;
}

}

Json encode(const Entry& entry) {
    Json json;
    json["t"] = entry.t.count();
    std::visit([&](const auto& record) { put(json, record); }, entry.record);
    return json;
}

Entry decode(const Json& json) {
    Entry entry;
    entry.t = std::chrono::microseconds(json.at("t").get<std::int64_t>());
    const auto type = json.at("type").get<std::string>();
    if (type == "caps") {
        entry.record = get_caps(json);
    } else if (type == "event") {
        entry.record = get_event(json, entry.t);
    } else if (type == "active") {
        entry.record = ActiveRecord{json.at("on").get<bool>()};
    } else if (type == "settings") {
        entry.record = get_settings(json);
    } else if (type == "command") {
        entry.record = get_command(json, entry.t);
    } else if (type == "state") {
        entry.record = get_state(json, entry.t);
    } else {
        throw std::invalid_argument("unknown record type '" + type + "'");
    }
    return entry;
}

}
