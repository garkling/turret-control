#ifndef TURRET_TRANSPORT_SIM_PARAMS_HPP
#define TURRET_TRANSPORT_SIM_PARAMS_HPP

#include <turret/contract.hpp>

#include <chrono>

namespace transport {

// simulated turret
struct SimParams {
    turret::Limits limits{};

    // one-way delay of a command on its way to the turret
    std::chrono::milliseconds latency{20};
    // time constant of the drive lag
    std::chrono::milliseconds tau{40};
    // gain of the internal angle controller, 1/s
    double kp = 15;
    // above core profile limit
    double max_accel_dps2 = 4000;
    std::chrono::milliseconds shot_interval{100};

    // the gimbal stops and pending shots are dropped without commands for this long
    std::chrono::milliseconds watchdog{200};
    std::chrono::microseconds physics_step{1000};
    double state_rate_hz = 50;
};

}

#endif
