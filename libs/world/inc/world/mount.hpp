#ifndef TURRET_WORLD_MOUNT_HPP
#define TURRET_WORLD_MOUNT_HPP

#include <world/arena.hpp>
#include <world/geometry.hpp>
#include <world/shot.hpp>

#include <turret/contract.hpp>

namespace world {

// how high the turret may stand: a platform above the floor or a pit below it
struct MountRange {
    double min = 0;
    double max = 0;
};

/**
 * At both ends no target in the zone can be hit: at max even the farthest one is below pitch_min,
 * at min (a pit) even the farthest one is above pitch_max.
 * So the operator can set up both "too high" and "too low"
 */
[[nodiscard]] MountRange mount_range(
    const turret::Limits& limits,
    const Zone& zone,
    const TurretGeometry& geometry,
    double target_radius = 0.1,
    double margin = 0.05,
    double speed = bead_speed
) noexcept;

}

#endif
