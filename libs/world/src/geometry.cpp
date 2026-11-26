#include <world/geometry.hpp>

#include <cmath>
#include <numbers>

namespace world {

namespace {

constexpr double radians(const double degrees) noexcept {
    return degrees * std::numbers::pi / 180.0;
}

}

double dot(const Vec3& a, const Vec3& b) noexcept {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

double length(const Vec3& v) noexcept {
    return std::sqrt(dot(v, v));
}

double horizontal_distance(const Vec3& v) noexcept {
    return std::hypot(v.x, v.z);
}

Vec3 direction(const double yaw_deg, const double pitch_deg) noexcept {
    const double yaw = radians(yaw_deg);
    const double pitch = radians(pitch_deg);
    return {std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
}

Vec3 pitch_axis(const TurretGeometry& geometry, const double mount) noexcept {
    return {0, mount + geometry.pitch_axis_height, 0};
}

Vec3 muzzle(const TurretGeometry& geometry, const double yaw_deg, const double pitch_deg, const double mount) noexcept {
    // the barrel' own "up" is the direction pitched by another 90°
    return pitch_axis(geometry, mount)
        + direction(yaw_deg, pitch_deg) * geometry.muzzle_forward
        - direction(yaw_deg, pitch_deg + 90) * geometry.muzzle_below;
}

}
