#include <world/shot.hpp>

#include <cmath>
#include <optional>

namespace world {

namespace {

// where along the segment a..b (0..1) it first enters the ball, if it does
std::optional<double> enters(const Vec3& a, const Vec3& b, const Target& target) noexcept {
    const Vec3 d = b - a;
    const Vec3 m = a - target.position;
    const double qa = dot(d, d);
    const double qb = 2 * dot(m, d);
    const double qc = dot(m, m) - target.radius * target.radius;
    if (qc <= 0) {
        return 0.0;  // starts inside
    }
    const double disc = qb * qb - 4 * qa * qc;
    if (qa == 0 || disc < 0) {
        return std::nullopt;
    }
    const double s = (-qb - std::sqrt(disc)) / (2 * qa);
    if (s < 0 || s > 1) {
        return std::nullopt;
    }
    return s;
}

}

Shot fire(
    const TurretGeometry& geometry,
    const double yaw_deg,
    const double pitch_deg,
    const double mount,
    const double speed
) noexcept {
    return {
        muzzle(geometry, yaw_deg, pitch_deg, mount),
        direction(yaw_deg, pitch_deg) * speed
    };
}

Vec3 position(const Shot& shot, const double t) noexcept {
    Vec3 p = shot.origin + shot.velocity * t;
    p.y -= gravity * t * t / 2;
    return p;
}

Impact trace(
    const Shot& shot,
    const std::span<const Target> targets,
    const double max_time,
    const double step
) {
    Vec3 a = shot.origin;
    for (double t = 0; t < max_time; t += step) {
        const Vec3 b = position(shot, t + step);

        Impact impact;
        double first = 2;
        for (std::size_t i = 0; i < targets.size(); ++i) {
            if (const auto s = enters(a, b, targets[i]); s && *s < first) {
                first = *s;
                impact = {
                    .kind = Impact::Kind::Target,
                    .target = i,
                    .point = a + (b - a) * *s,
                    .time = t + step * *s
                };
            }
        }
        if (a.y > 0 && b.y <= 0) {
            const double s = a.y / (a.y - b.y);
            if (s < first) {
                first = s;
                impact = {
                    .kind = Impact::Kind::Floor,
                    .target = 0,
                    .point = a + (b - a) * s,
                    .time = t + step * s
                };
                impact.point.y = 0;
            }
        }
        if (impact.kind != Impact::Kind::None) {
            return impact;
        }
        a = b;
    }
    return {
        .kind = Impact::Kind::None,
        .target = 0,
        .point = position(shot, max_time),
        .time = max_time
    };
}

}
