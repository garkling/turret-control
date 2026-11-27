#include "arena_model.hpp"

#include <world/aim.hpp>
#include <world/shot.hpp>

#include <QVariantMap>

#include <spdlog/spdlog.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace {

constexpr double cm = 100;
constexpr double new_target_distance = 2.0;
// new targets keep at least this far from the others
constexpr double spacing = 0.4;
constexpr double target_radius = 0.1;

constexpr int path_pieces = 4;

QVariantMap point(const world::Vec3& p) {
    return {{"x", p.x * cm}, {"y", p.y * cm}, {"z", p.z * cm}};
}

QString reach_name(const world::Reach reach) {
    switch (reach) {
    case world::Reach::Centre: return QStringLiteral("centre");
    case world::Reach::Edge: return QStringLiteral("edge");
    case world::Reach::None: return QStringLiteral("none");
    }
    return {};
}

world::Vec3 on_floor(const double bearing_deg, const double distance) {
    const double a = bearing_deg * std::numbers::pi / 180;
    return {distance * std::sin(a), 0, -distance * std::cos(a)};
}

}

ArenaModel::ArenaModel(const turret::Limits& limits, QObject* parent)
    : QObject(parent),
      limits_(limits),
      targets_(world::Zone{}, target_radius, world::max_lift(limits_, world::Zone{}, geometry_)),
      max_mount_(world::max_mount(limits_, targets_.zone(), geometry_, target_radius)) {
    targets_.add(on_floor(0, 2.0));
    targets_.add(on_floor(40, 1.4));
    targets_.add(on_floor(-130, 2.6));
    refresh();
}

void ArenaModel::addTarget() {
    constexpr std::array bearings{0.0, 45.0, -45.0, 90.0, -90.0, 135.0, -135.0, 180.0};
    for (const double bearing : bearings) {
        const world::Vec3 spot = on_floor(bearing, new_target_distance);
        const bool free = std::ranges::none_of(targets_.all(), [&](const world::Target& target) {
            return world::horizontal_distance(target.position - spot) < spacing;
        });
        if (free) {
            if (targets_.add(spot)) {
                refresh();
            }
            return;
        }
    }
}

bool ArenaModel::valid(const int index) const noexcept {
    return index >= 0 && static_cast<std::size_t>(index) < targets_.all().size();
}

void ArenaModel::removeTarget(const int index) {
    if (!valid(index)) {
        return;
    }
    targets_.remove(static_cast<std::size_t>(index));
    refresh();
}

void ArenaModel::moveTarget(const int index, const double x, const double z) {
    if (!valid(index)) {
        return;
    }
    targets_.move(static_cast<std::size_t>(index), {x / cm, 0, z / cm});
    refresh();
}

void ArenaModel::setTargetLift(const int index, const double lift) {
    if (!valid(index)) {
        return;
    }
    targets_.lift(static_cast<std::size_t>(index), lift / cm);
    refresh();
}

void ArenaModel::resetHits() {
    hits_ = 0;
    traced_ = 0;
    emit shotsChanged();
}

void ArenaModel::observe(const turret::State& state) {
    // the first state, or a reconnect that restarted the counter: nothing to trace yet
    if (!last_fired_ || state.shots_fired < *last_fired_) {
        last_fired_ = state.shots_fired;
        return;
    }
    const std::uint32_t fired = state.shots_fired - *last_fired_;
    last_fired_ = state.shots_fired;
    for (std::uint32_t i = 0; i < fired; ++i) {
        trace(state.yaw_deg, state.pitch_deg);
    }
    if (fired > 0) {
        emit shotsChanged();
    }
}

void ArenaModel::trace(const double yaw_deg, const double pitch_deg) {
    const world::Shot shot = world::fire(geometry_, yaw_deg, pitch_deg, mount_);
    const world::Impact impact = world::trace(shot, targets_.all());

    QVariantList points;
    for (int k = 0; k <= path_pieces; ++k) {
        points.append(point(world::position(shot, impact.time * k / path_pieces)));
    }
    QString result;
    switch (impact.kind) {
    case world::Impact::Kind::Target:
        result = QStringLiteral("hit");
        spdlog::info("shot {}: yaw {:.2f} deg, pitch {:.2f} deg, hit target {}", next_shot_ + 1, yaw_deg, pitch_deg,
                     impact.target + 1);
        break;
    case world::Impact::Kind::Floor:
        result = QStringLiteral("miss");
        spdlog::info("shot {}: yaw {:.2f} deg, pitch {:.2f} deg, miss, floor at ({:.2f}, {:.2f}) m", next_shot_ + 1,
                     yaw_deg, pitch_deg, impact.point.x, impact.point.z);
        break;
    case world::Impact::Kind::None:
        result = QStringLiteral("none");
        spdlog::info("shot {}: yaw {:.2f} deg, pitch {:.2f} deg, no impact", next_shot_ + 1, yaw_deg, pitch_deg);
        break;
    }

    const QVariantMap entry{
        {"id", next_shot_},
        {"points", points},
        {"result", result},
        {"target", static_cast<int>(impact.target)},
        {"impact", point(impact.point)},
    };
    const auto slot = static_cast<qsizetype>(static_cast<std::size_t>(next_shot_) % shot_slots_);
    if (slot < shots_.size()) {
        shots_[slot] = entry;
    } else {
        shots_.append(entry);
    }
    ++next_shot_;
    ++traced_;
    if (impact.kind == world::Impact::Kind::Target) {
        ++hits_;
    }
}

void ArenaModel::set_mount_height(const double value) {
    const double mount = std::clamp(value / cm, 0.0, max_mount_);
    if (mount == mount_) {
        return;
    }
    mount_ = mount;
    emit mountChanged();
    refresh();
}

void ArenaModel::refresh() {
    list_.clear();
    for (const world::Target& target : targets_.all()) {
        const world::AimSolution aim = world::required_aim(target.position, mount_, geometry_, limits_, target.radius);
        list_.append(QVariantMap{
            {"x", target.position.x * cm},
            {"y", target.position.y * cm},
            {"z", target.position.z * cm},
            {"radius", target.radius * cm},
            {"lift", target.lift * cm},
            {"bearing", aim.yaw_deg},
            {"distance", world::horizontal_distance(target.position)},
            {"pitch", aim.pitch_deg},
            {"reach", reach_name(aim.reach)},
        });
    }
    emit targetsChanged();
}
