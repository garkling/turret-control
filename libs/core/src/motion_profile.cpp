#include <core/motion_profile.hpp>

#include <algorithm>
#include <cmath>

namespace core {

void AxisProfile::reset(const double position) noexcept {
    position_ = position;
    velocity_ = 0;
}

double AxisProfile::step(
    const double target,
    const Seconds dt,
    const double max_rate,
    const double max_accel
) noexcept {
    const double t = dt.count();
    if (t <= 0) {
        return position_;
    }
    const double error = target - position_;
    const double dv = max_accel * t;

    // fastest speed that still stops on the target when braking by dv every step:
    // v * t/2 + v^2/(2a) = |error|
    const double stop_rate = max_accel * (std::sqrt(t * t / 4 + 2 * std::abs(error) / max_accel) - t / 2);
    const double desired = std::copysign(std::min(max_rate, stop_rate), error);
    const double velocity = std::clamp(desired, velocity_ - dv, velocity_ + dv);
    const double next = position_ + velocity * t;

    // the step lands on or past the target slowly enough to stop by the next step:
    // stay on the target and drop the remaining speed within the acceleration limit
    const bool reaches = (target - next) * error <= 0;
    if (reaches && std::abs(velocity) <= dv) {
        position_ = target;
        velocity_ = std::abs(velocity_) <= dv ? 0.0 : velocity;
        return position_;
    }
    position_ = next;
    velocity_ = velocity;
    return position_;
}

MotionProfile::MotionProfile(const double max_rate_dps, const double max_accel_dps2) noexcept
    : max_rate_(max_rate_dps), max_accel_(max_accel_dps2) {}

void MotionProfile::configure(const double max_rate_dps, const double max_accel_dps2) noexcept {
    max_rate_ = max_rate_dps;
    max_accel_ = max_accel_dps2;
}

void MotionProfile::reset(const Aim aim) noexcept {
    yaw_.reset(aim.yaw_deg);
    pitch_.reset(aim.pitch_deg);
}

Aim MotionProfile::step(const Aim target, Seconds dt) noexcept {
    dt = std::min(dt, max_step);
    yaw_.step(target.yaw_deg, dt, max_rate_, max_accel_);
    pitch_.step(target.pitch_deg, dt, max_rate_, max_accel_);
    return setpoint();
}

}
