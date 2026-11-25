#include <core/positional_mapper.hpp>

namespace core {

namespace {

constexpr double cm_per_inch = 2.54;

}

PositionalMapper::PositionalMapper(const Settings& settings, const turret::Limits& limits) : limits_(limits) {
    configure(settings);
}

void PositionalMapper::configure(const Settings& settings) {
    yaw_per_count_ = 360.0 * cm_per_inch / (settings.cm_per_360 * settings.dpi);
    // dy < 0 is the mouse moving away from the user, which raises the barrel
    const double sign = settings.invert_pitch ? 1.0 : -1.0;
    pitch_per_count_ = sign * yaw_per_count_ * settings.pitch_scale;
}

void PositionalMapper::move(const input::Move& move) noexcept {
    const Aim moved{target_.yaw_deg + yaw_per_count_ * move.dx, target_.pitch_deg + pitch_per_count_ * move.dy};
    target_ = clamp_to_limits(moved, limits_);
}

void PositionalMapper::reset(const Aim target) noexcept {
    target_ = clamp_to_limits(target, limits_);
}

}
