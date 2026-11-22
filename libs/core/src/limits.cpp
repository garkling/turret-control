#include <core/limits.hpp>

#include <algorithm>

namespace core {

Aim clamp_to_limits(Aim aim, const turret::Limits& limits) noexcept {
    aim.yaw_deg = std::clamp(aim.yaw_deg, limits.yaw_min_deg, limits.yaw_max_deg);
    aim.pitch_deg = std::clamp(aim.pitch_deg, limits.pitch_min_deg, limits.pitch_max_deg);
    return aim;
}

}
