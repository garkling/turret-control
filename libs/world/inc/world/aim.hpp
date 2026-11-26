#ifndef TURRET_WORLD_AIM_HPP
#define TURRET_WORLD_AIM_HPP

#include <world/geometry.hpp>
#include <world/shot.hpp>

#include <turret/contract.hpp>

namespace world {

struct AimSolution {
    // bearing of the point, -180..180
    double yaw_deg = 0;
    // may be outside the limits, then reachable is false
    double pitch_deg = 0;
    bool reachable = false;
};

/**
 * Yaw and pitch that put the shot, gravity included, through the point.
 * Takes the flat solution; a point higher than the shot can reach at all
 * gets the steepest pitch searched and reachable = false
 */
[[nodiscard]] AimSolution required_aim(
    const Vec3& point,
    double mount,
    const TurretGeometry& geometry,
    const turret::Limits& limits,
    double speed = bead_speed
) noexcept;

}

#endif
