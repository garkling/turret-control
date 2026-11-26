#ifndef TURRET_WORLD_SHOT_HPP
#define TURRET_WORLD_SHOT_HPP

#include <world/arena.hpp>
#include <world/geometry.hpp>

#include <cstddef>
#include <span>

namespace world {

inline constexpr double gravity = 9.81;
// a bit above the gel bead (ball) real speed, m/s
inline constexpr double bead_speed = 30.0;

// a straight shot from the muzzle that drops under gravity
struct Shot {
    Vec3 origin;
    Vec3 velocity;
};

[[nodiscard]] Shot fire(
    const TurretGeometry& geometry,
    double yaw_deg,
    double pitch_deg,
    double mount,
    double speed = bead_speed
) noexcept;

// y -= g·t²/2
[[nodiscard]] Vec3 position(const Shot& shot, double t) noexcept;

struct Impact {
    enum class Kind { Target, Floor, None };

    Kind kind = Kind::None;
    // index into the targets, for Kind::Target
    std::size_t target = 0;
    Vec3 point;
    double time = 0;
};

// the first target or the floor the shot runs into within max_time
// the floor counts only when crossed from above
[[nodiscard]] Impact trace(
    const Shot& shot,
    std::span<const Target> targets,
    double max_time = 1.0,
    double step = 0.001
);

}

#endif
