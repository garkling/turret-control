#ifndef TURRET_CONTRACT_HPP
#define TURRET_CONTRACT_HPP

#include <chrono>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>

namespace turret {

using Clock = std::chrono::steady_clock;

struct Limits {
    double yaw_min_deg = -250, yaw_max_deg = 250;
    double pitch_min_deg = -25, pitch_max_deg = 30;
    double max_rate_dps = 540;
    int max_burst = 5;
};

struct Capabilities {
    std::string name;
    std::string firmware;
    Limits limits;
    bool accepts_angle = true;
    bool accepts_rate = true;
    bool reports_angle = true;
    double state_rate_hz = 50;
};

enum class ControlMode : std::uint8_t { Angle, Rate };

struct Command {
    std::uint32_t seq = 0;
    Clock::time_point stamp{};
    ControlMode mode = ControlMode::Angle;
    // degrees in Angle mode, degrees per second in Rate mode
    double yaw = 0;
    double pitch = 0;
    std::uint8_t fire_count = 0;
    bool enabled = false;
};

enum class LinkStatus : std::uint8_t { Disconnected, Connecting, Ready, Fault };

struct State {
    Clock::time_point stamp{};
    LinkStatus status = LinkStatus::Disconnected;
    double yaw_deg = 0, pitch_deg = 0;
    double yaw_rate_dps = 0, pitch_rate_dps = 0;
    std::uint32_t last_ack_seq = 0;
    std::uint32_t shots_fired = 0;
    std::string fault;
};

class LinkError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * Transport to a turret: real hardware or a simulator.
 * connect() identifies the device and may throw LinkError, send() never blocks,
 * poll() returns the newest state if one arrived since the last call
 */
class ITurretLink {
public:
    virtual ~ITurretLink() = default;
    virtual Capabilities connect() = 0;
    virtual void disconnect() noexcept = 0;
    virtual void send(const Command& cmd) = 0;
    virtual std::optional<State> poll() = 0;
};

}

#endif
