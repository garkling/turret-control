#include <world/reach.hpp>

#include <world/aim.hpp>

namespace world {

namespace {

constexpr double search_span = 10.0;
constexpr int iterations = 60;

// bisection on [0, search_span] for the value where pitch_of(value) crosses pitch_deg;
// rising says whether the pitch grows with the value
template <typename PitchOf>
double crossing(const PitchOf& pitch_of, const double pitch_deg, const bool rising) noexcept {
    double low = 0;
    double high = search_span;
    for (int i = 0; i < iterations; ++i) {
        const double mid = (low + high) / 2;
        if ((pitch_of(mid) < pitch_deg) == rising) {
            low = mid;
        } else {
            high = mid;
        }
    }
    return (low + high) / 2;
}

}

double max_mount(
    const turret::Limits& limits,
    const Zone& zone,
    const TurretGeometry& geometry,
    const double target_radius,
    const double margin,
    const double speed
) noexcept {
    const Vec3 farthest{0, target_radius, -zone.max_distance};
    // the higher the turret stands, the lower it has to aim
    const auto pitch_of = [&](const double mount) {
        return required_aim(farthest, mount, geometry, limits, speed).pitch_deg;
    };
    return crossing(pitch_of, limits.pitch_min_deg, false) + margin;
}

double max_lift(
    const turret::Limits& limits,
    const Zone& zone,
    const TurretGeometry& geometry,
    const double target_radius,
    const double margin,
    const double speed
) noexcept {
    // the higher the target, the higher the turret on the floor has to aim
    const auto pitch_of = [&](const double lift) {
        const Vec3 farthest{0, lift + target_radius, -zone.max_distance};
        return required_aim(farthest, 0, geometry, limits, speed).pitch_deg;
    };
    return crossing(pitch_of, limits.pitch_max_deg, true) + margin;
}

}
