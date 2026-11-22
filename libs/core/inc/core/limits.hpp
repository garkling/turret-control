#ifndef TURRET_CORE_LIMITS_HPP
#define TURRET_CORE_LIMITS_HPP

#include <turret/contract.hpp>

namespace core {

struct Aim {
    double yaw_deg = 0;
    double pitch_deg = 0;
};

[[nodiscard]] Aim clamp_to_limits(Aim aim, const turret::Limits& limits) noexcept;

}

#endif
