#ifndef TURRET_WORLD_ARENA_HPP
#define TURRET_WORLD_ARENA_HPP

#include <world/geometry.hpp>

#include <cstddef>
#include <vector>

namespace world {

// a ball lying on the floor
struct Target {
    Vec3 position;
    double radius = 0.1;
};

// targets stand in a ring around the turret
struct Zone {
    double min_distance = 0.6;
    double max_distance = 3.0;
};

// a point on the floor moved into the zone along its bearing
[[nodiscard]] Vec3 clamp_to_zone(const Zone& zone, const Vec3& point) noexcept;

class Targets {
public:
    static constexpr std::size_t max_count = 5;

    explicit Targets(const Zone& zone = {}, double radius = 0.1);

    // false when there are max_count targets already
    bool add(const Vec3& floor_point);
    void remove(std::size_t index);
    void move(std::size_t index, const Vec3& floor_point);

    [[nodiscard]] const std::vector<Target>& all() const noexcept { return targets_; }
    [[nodiscard]] const Zone& zone() const noexcept { return zone_; }
    [[nodiscard]] double radius() const noexcept { return radius_; }

private:
    [[nodiscard]] Target place(const Vec3& floor_point) const noexcept;

    Zone zone_;
    double radius_;
    std::vector<Target> targets_;
};

}

#endif
