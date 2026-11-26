#include <world/mount.hpp>

#include <world/aim.hpp>

namespace world {

namespace {

constexpr double search_span = 10.0;
constexpr int iterations = 60;

// the mount height where the required pitch for point crosses pitch_deg,the pitch falls as the mount rises
double mount_for_pitch(
    const Vec3& point,
    const double pitch_deg,
    const TurretGeometry& geometry,
    const turret::Limits& limits,
    const double speed
) noexcept {
    double low = -search_span;
    double high = search_span;
    for (int i = 0; i < iterations; ++i) {
        const double mid = (low + high) / 2;
        if (required_aim(point, mid, geometry, limits, speed).pitch_deg > pitch_deg) {
            low = mid;
        } else {
            high = mid;
        }
    }
    return (low + high) / 2;
}

}

MountRange mount_range(
    const turret::Limits& limits,
    const Zone& zone,
    const TurretGeometry& geometry,
    const double target_radius,
    const double margin,
    const double speed
) noexcept {
    // the farthest target needs the flattest angle, so it is the last one to go out of reach
    const Vec3 farthest{0, target_radius, -zone.max_distance};
    return {
        .min = mount_for_pitch(farthest, limits.pitch_max_deg, geometry, limits, speed) - margin,
        .max = mount_for_pitch(farthest, limits.pitch_min_deg, geometry, limits, speed) + margin,
    };
}

}
