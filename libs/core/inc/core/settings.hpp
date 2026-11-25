#ifndef TURRET_CORE_SETTINGS_HPP
#define TURRET_CORE_SETTINGS_HPP

#include <chrono>

namespace core {

// operator settings; turret limits come from Capabilities
struct Settings {
    // cm of mouse travel for a full 360° yaw turn, at the mouse's DPI
    double cm_per_360 = 30;
    double dpi = 800;
    double pitch_scale = 1;
    bool invert_pitch = false;

    double max_accel_dps2 = 2000;
    std::chrono::milliseconds min_shot_interval{200};
    double command_rate_hz = 50;
};

}

#endif
