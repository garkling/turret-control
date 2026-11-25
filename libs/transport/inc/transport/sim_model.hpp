#ifndef TURRET_TRANSPORT_SIM_MODEL_HPP
#define TURRET_TRANSPORT_SIM_MODEL_HPP

#include <transport/sim_params.hpp>

#include <turret/contract.hpp>

#include <cstdint>
#include <deque>
#include <optional>

namespace transport {

/**
 * Deterministic turret physics, driven by the caller clock.
 * A command takes effect latency after it was sent. Each axis runs a P controller
 * (Angle) or follows the commanded rate (Rate) through a first-order lag with
 * bounded velocity and acceleration, and stays inside the limits.
 * Without a fresh enabled command the gimbal brakes to a stop and nothing fires
 */
class SimModel {
public:
    SimModel(const SimParams& params, turret::Clock::time_point start);

    void receive(const turret::Command& command, turret::Clock::time_point sent);
    // integrates in physics_step increments up to now
    void advance(turret::Clock::time_point now);

    [[nodiscard]] turret::State state() const;
    [[nodiscard]] const SimParams& params() const noexcept { return params_; }

private:
    struct Axis {
        double position = 0;
        double velocity = 0;
    };

    struct InFlight {
        turret::Clock::time_point arrives;
        turret::Command command;
    };

    void deliver(const turret::Command& command);
    void step();
    void step_axis(Axis& axis, double target, double min, double max, bool active) const;
    void step_fire(bool active);
    [[nodiscard]] bool active() const;

    SimParams params_;
    turret::Clock::time_point time_;
    std::deque<InFlight> in_flight_;
    std::optional<turret::Command> command_;
    turret::Clock::time_point command_time_{};
    Axis yaw_;
    Axis pitch_;
    std::uint32_t pending_shots_ = 0;
    std::uint32_t shots_fired_ = 0;
    std::optional<turret::Clock::time_point> last_shot_;
};

}

#endif
