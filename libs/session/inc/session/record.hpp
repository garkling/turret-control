#ifndef TURRET_SESSION_RECORD_HPP
#define TURRET_SESSION_RECORD_HPP

#include <core/settings.hpp>
#include <input/event.hpp>
#include <turret/contract.hpp>

#include <chrono>
#include <variant>

namespace session {

// written in the header line of every session file
inline constexpr int format_version = 1;

struct ActiveRecord {
    bool on = false;
};

using Record = std::variant<
    turret::Capabilities,
    input::Event,
    ActiveRecord,
    core::Settings,
    turret::Command,
    turret::State
>;

/**
 * One line of a session file. t is the time since the session started
 */
struct Entry {
    std::chrono::microseconds t{};
    Record record;
};

}

#endif
