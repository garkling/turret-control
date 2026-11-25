#ifndef TURRET_CORE_MOTION_PROFILE_HPP
#define TURRET_CORE_MOTION_PROFILE_HPP

#include <core/limits.hpp>

#include <chrono>

namespace core {

using Seconds = std::chrono::duration<double>;

/**
 * Trapezoidal profile on one axis: the position follows the target with
 * bounded velocity and acceleration and brakes so that it stops on the target
 */
class AxisProfile {
public:
    void reset(double position) noexcept;
    double step(double target, Seconds dt, double max_rate, double max_accel) noexcept;

    [[nodiscard]] double position() const noexcept { return position_; }
    [[nodiscard]] double velocity() const noexcept { return velocity_; }

private:
    double position_ = 0;
    double velocity_ = 0;
};

// yaw and pitch profiles with shared limits, in degrees and degrees per second
class MotionProfile {
public:
    // longer steps are cut to this, so a late tick doesn't jerk the turret
    static constexpr Seconds max_step{0.05};

    MotionProfile(double max_rate_dps, double max_accel_dps2) noexcept;

    void configure(double max_rate_dps, double max_accel_dps2) noexcept;
    void reset(Aim aim) noexcept;
    Aim step(Aim target, Seconds dt) noexcept;

    [[nodiscard]] Aim setpoint() const noexcept {
        return {yaw_.position(), pitch_.position()};
    }

private:
    double max_rate_;
    double max_accel_;
    AxisProfile yaw_;
    AxisProfile pitch_;
};

}

#endif
