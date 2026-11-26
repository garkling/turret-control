#include <world/aim.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace world {

namespace {

// the steepest pitch searched
// the flat solution's height at a fixed distance grows with pitch up to here
constexpr double steepest = 85.0;
constexpr int iterations = 60;

// how close the found pitch must bring the shot to the point to count as a solution, m
constexpr double hit_tolerance = 1e-3;


// height of the shot where it has flown the point's horizontal distance, NaN if it never gets there
double height_at(
    const Vec3& point,
    const double yaw,
    const double pitch,
    const double mount,
    const TurretGeometry& geometry,
    const double speed
) noexcept {
    const Shot shot = fire(geometry, yaw, pitch, mount, speed);
    const Vec3 to_point = point - shot.origin;
    const double horizontal_speed = std::hypot(shot.velocity.x, shot.velocity.z);
    const double distance = std::hypot(to_point.x, to_point.z);
    if (horizontal_speed <= 0 || dot({to_point.x, 0, to_point.z}, {shot.velocity.x, 0, shot.velocity.z}) <= 0) {
        return std::nan("");
    }
    return position(shot, distance / horizontal_speed).y;
}

}

AimSolution required_aim(
    const Vec3& point,
    const double mount,
    const TurretGeometry& geometry,
    const turret::Limits& limits,
    const double radius,
    const double speed
) noexcept {
    AimSolution solution;
    solution.yaw_deg = std::atan2(point.x, -point.z) * 180.0 / std::numbers::pi;

    // bisection on pitch: below the point -> raise, above -> lower
    double low = -steepest;
    double high = steepest;
    for (int i = 0; i < iterations; ++i) {
        const double mid = (low + high) / 2;
        const double h = height_at(point, solution.yaw_deg, mid, mount, geometry, speed);
        if (std::isnan(h) || h < point.y) {
            low = mid;
        } else {
            high = mid;
        }
    }
    solution.pitch_deg = (low + high) / 2;

    const double reached = height_at(point, solution.yaw_deg, solution.pitch_deg, mount, geometry, speed);
    const bool hits = !std::isnan(reached) && std::abs(reached - point.y) < hit_tolerance;
    if (hits && solution.pitch_deg >= limits.pitch_min_deg && solution.pitch_deg <= limits.pitch_max_deg) {
        solution.reach = Reach::Centre;
    } else if (radius > 0) {
        // one shot at the nearest limit tells whether the ball is still clipped
        const double nearest = std::clamp(solution.pitch_deg, limits.pitch_min_deg, limits.pitch_max_deg);
        const Target ball{point, radius};
        const Impact impact = trace(fire(geometry, solution.yaw_deg, nearest, mount, speed), {&ball, 1});
        if (impact.kind == Impact::Kind::Target) {
            solution.reach = Reach::Edge;
        }
    }
    return solution;
}

}
