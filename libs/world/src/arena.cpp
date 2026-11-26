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

Targets::Targets(const Zone& zone, const double radius, const double max_lift)
    : zone_(zone), radius_(radius), max_lift_(max_lift) {}

bool Targets::add(const Vec3& floor_point, const double lift) {
    if (targets_.size() >= max_count) {
        return false;
    }
    targets_.push_back(place(floor_point, lift));
    return true;
}

void Targets::remove(const std::size_t index) {
    if (index >= targets_.size()) {
        throw std::out_of_range("no target with this index");
    }
    targets_.erase(targets_.begin() + static_cast<std::ptrdiff_t>(index));
}

void Targets::move(const std::size_t index, const Vec3& floor_point) {
    Target& target = targets_.at(index);
    target = place(floor_point, target.lift);
}

void Targets::lift(const std::size_t index, const double height) {
    Target& target = targets_.at(index);
    target = place(target.position, height);
}

Target Targets::place(const Vec3& floor_point, const double lift) const noexcept {
    const double height = std::clamp(lift, 0.0, max_lift_);
    Vec3 position = clamp_to_zone(zone_, floor_point);
    position.y = height + radius_;
    return {position, radius_, height};
}

}
