#ifndef TURRET_WORLD_GEOMETRY_HPP
#define TURRET_WORLD_GEOMETRY_HPP

namespace world {

// the scene axes: Y up, yaw 0 looks along -Z, the yaw axis stands at x = z = 0
struct Vec3 {
    double x = 0;
    double y = 0;
    double z = 0;

    friend Vec3 operator+(const Vec3& a, const Vec3& b) noexcept {
        return {a.x + b.x, a.y + b.y, a.z + b.z};
    }
    friend Vec3 operator-(const Vec3& a, const Vec3& b) noexcept {
        return {a.x - b.x, a.y - b.y, a.z - b.z};
    }
    friend Vec3 operator*(const Vec3& a, const double k) noexcept {
        return {a.x * k, a.y * k, a.z * k};
    }
    friend Vec3 operator*(const double k, const Vec3& a) noexcept {
        return a * k;
    }
};

[[nodiscard]] double dot(const Vec3& a, const Vec3& b) noexcept;
[[nodiscard]] double length(const Vec3& v) noexcept;
[[nodiscard]] double horizontal_distance(const Vec3& v) noexcept;      // distance from the yaw axis along the floor

// the physical turret, not 3D model
struct TurretGeometry {
    // above the floor, or above the platform the turret stands on
    double pitch_axis_height = 0.167;
    // the muzzle relative to the pitch axis, along the barrel and below it
    double muzzle_forward = 0.130;
    double muzzle_below = 0.0085;
};

// unit vector along the barrel: yaw+ turns right seen from above, pitch+ up
[[nodiscard]] Vec3 direction(double yaw_deg, double pitch_deg) noexcept;

// mount: height of the floor the turret stands on, negative in a pit
[[nodiscard]] Vec3 pitch_axis(const TurretGeometry& geometry, double mount) noexcept;
[[nodiscard]] Vec3 muzzle(const TurretGeometry& geometry, double yaw_deg, double pitch_deg, double mount) noexcept;

}

#endif
