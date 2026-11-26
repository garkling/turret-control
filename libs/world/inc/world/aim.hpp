#ifndef TURRET_WORLD_AIM_HPP
#define TURRET_WORLD_AIM_HPP

#include <world/geometry.hpp>
#include <world/shot.hpp>

#include <turret/contract.hpp>

namespace world {

// Centre: the pitch for the centre is within the limits
// Edge: it isn't, but a shot at the nearest limit still clips the ball
// None: nothing of it can be hit
enum class Reach { Centre, Edge, None };

struct AimSolution {
    // bearing of the point, -180..180
    double yaw_deg = 0;
    // for the centre, may be outside the limits
    double pitch_deg = 0;
    Reach reach = Reach::None;
};

/**
 * Yaw and pitch that put the shot, gravity included, through the point.
 * Takes the flat solution; a point higher than the shot can reach at all
 * gets the steepest pitch searched. With radius > 0 the point is a ball's centre,
 * and a ball only clipped at a pitch limit counts as Edge
 */
[[nodiscard]] AimSolution required_aim(
    const Vec3& point,
    double mount,
    const TurretGeometry& geometry,
    const turret::Limits& limits,
    double radius = 0,
    double speed = bead_speed
) noexcept;

}

#endif
