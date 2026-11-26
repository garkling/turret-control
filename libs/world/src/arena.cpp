#include <world/arena.hpp>

#include <algorithm>
#include <stdexcept>

namespace world {

Vec3 clamp_to_zone(const Zone& zone, const Vec3& point) noexcept {
    const double distance = horizontal_distance(point);
    if (distance == 0) {
        return {0, 0, -zone.min_distance};
    }
    const double k = std::clamp(distance, zone.min_distance, zone.max_distance) / distance;
    return {point.x * k, 0, point.z * k};
}

Targets::Targets(const Zone& zone, const double radius) : zone_(zone), radius_(radius) {}

bool Targets::add(const Vec3& floor_point) {
    if (targets_.size() >= max_count) {
        return false;
    }
    targets_.push_back(place(floor_point));
    return true;
}

void Targets::remove(const std::size_t index) {
    if (index >= targets_.size()) {
        throw std::out_of_range("no target with this index");
    }
    targets_.erase(targets_.begin() + static_cast<std::ptrdiff_t>(index));
}

void Targets::move(const std::size_t index, const Vec3& floor_point) {
    targets_.at(index) = place(floor_point);
}

Target Targets::place(const Vec3& floor_point) const noexcept {
    Vec3 position = clamp_to_zone(zone_, floor_point);
    position.y = radius_;
    return {position, radius_};
}

}
