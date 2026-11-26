#ifndef TURRET_WORLD_REACH_HPP
#define TURRET_WORLD_REACH_HPP

#include <world/arena.hpp>
#include <world/geometry.hpp>
#include <world/shot.hpp>

#include <turret/contract.hpp>

namespace world {

/**
 * How far the setups go, so the operator can put targets out of reach both ways.
 * Each is the point where even the farthest target in the zone (the flattest angle,
 * the last to go out of reach) can no longer be clipped: the aim goes to the ball's
 * nearest edge, top or bottom, and margin covers the rest of its curve
 */

// the turret on a platform this high: the farthest target on the floor needs less than pitch_min
[[nodiscard]] double max_mount(
    const turret::Limits& limits,
    const Zone& zone,
    const TurretGeometry& geometry,
    double target_radius = 0.1,
    double margin = 0.05,
    double speed = bead_speed
) noexcept;

// a target lifted this high above the floor: from the floor the farthest one needs more than pitch_max
[[nodiscard]] double max_lift(
    const turret::Limits& limits,
    const Zone& zone,
    const TurretGeometry& geometry,
    double margin = 0.05,
    double speed = bead_speed
) noexcept;

}

#endif
