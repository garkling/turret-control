#ifndef TURRET_CORE_SNAPSHOT_HPP
#define TURRET_CORE_SNAPSHOT_HPP

#include <core/fire_controller.hpp>
#include <core/limits.hpp>

#include <turret/contract.hpp>

#include <optional>

namespace core {

// what the GUI shows, copied out of the control loop once per tick
struct Snapshot {
    turret::Clock::time_point stamp{};
    Aim target;    // where the mouse points
    Aim setpoint;  // after the motion profile, what is sent
    std::optional<turret::State> state;  // newest state from the link; the turret is drawn from this
    FireState fire = FireState::Safe;
    int burst = 1;
    bool active = false;
    std::optional<turret::Clock::duration> input_latency;  // oldest input event of a command -> send()
    std::optional<turret::Clock::duration> link_latency;   // send() -> acknowledged in State
};

}

#endif
