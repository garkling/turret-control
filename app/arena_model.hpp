#ifndef TURRET_APP_ARENA_MODEL_HPP
#define TURRET_APP_ARENA_MODEL_HPP

#include <turret/contract.hpp>
#include <world/arena.hpp>
#include <world/shot.hpp>
#include <world/geometry.hpp>
#include <world/reach.hpp>

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

#include <array>
#include <cstdint>
#include <optional>
#include <QtQml/qqmlregistration.h>

/**
 * Bridge from world to QML: the targets, how high each is lifted and how high the turret
 * stands. Both heights go up to where nothing in the zone can be hit any more.
 * Each target carries the pitch a shot needs to hit it and whether that pitch is within
 * the limits; the yaw it needs is its bearing.
 * Shots: every time the turret's shot counter grows, a shot is traced from the angle in
 * the State at that moment; the hit or miss is decided right there, the scene only draws it
 */
class ArenaModel : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("created in main")

    Q_PROPERTY(double mountHeight READ mount_height WRITE set_mount_height NOTIFY mountChanged)
    Q_PROPERTY(double mountMax READ mount_max CONSTANT)
    Q_PROPERTY(double maxLift READ max_lift CONSTANT)
    Q_PROPERTY(double zoneMin READ zone_min CONSTANT)
    Q_PROPERTY(double zoneMax READ zone_max CONSTANT)
    Q_PROPERTY(int maxTargets READ max_targets CONSTANT)
    // {x, y, z, radius, lift (cm), bearing (deg), distance (m), pitch (deg), reach: centre | edge | none}
    Q_PROPERTY(QVariantList targets READ targets NOTIFY targetsChanged)
    // the last shots, a ring: {id, points: [{x, y, z}] along the path (cm), result: hit | miss | none,
    // target, impact {x, y, z}}; a slot gets a new id when it is reused
    Q_PROPERTY(QVariantList shots READ shots NOTIFY shotsChanged)
    // how many slots the ring has; the scene keeps this many delegates from the start
    Q_PROPERTY(int shotSlots READ shot_slots CONSTANT)
    // since the last reset
    Q_PROPERTY(int hits READ hits NOTIFY shotsChanged)
    Q_PROPERTY(int traced READ traced NOTIFY shotsChanged)

public:
    explicit ArenaModel(const turret::Limits& limits, QObject* parent = nullptr);

    // a free spot two metres away
    Q_INVOKABLE void addTarget();
    Q_INVOKABLE void removeTarget(int index);
    // a floor point in cm; it is moved into the zone
    Q_INVOKABLE void moveTarget(int index, double x, double z);
    // height of the ball's bottom above the floor, cm
    Q_INVOKABLE void setTargetLift(int index, double lift);
    Q_INVOKABLE void resetHits();

    // the newest turret state, traces the shots fired since the previous one
    void observe(const turret::State& state);

    [[nodiscard]] double mount_height() const noexcept { return mount_ * 100; }
    void set_mount_height(double cm);
    [[nodiscard]] double mount_max() const noexcept { return max_mount_ * 100; }
    [[nodiscard]] double max_lift() const noexcept { return targets_.max_lift() * 100; }
    [[nodiscard]] double zone_min() const noexcept { return targets_.zone().min_distance * 100; }
    [[nodiscard]] double zone_max() const noexcept { return targets_.zone().max_distance * 100; }
    [[nodiscard]] static int max_targets() noexcept { return world::Targets::max_count; }
    [[nodiscard]] QVariantList targets() const { return list_; }
    [[nodiscard]] QVariantList shots() const { return shots_; }
    [[nodiscard]] static int shot_slots() noexcept { return shot_slots_; }
    [[nodiscard]] int hits() const noexcept { return hits_; }
    [[nodiscard]] int traced() const noexcept { return traced_; }

    [[nodiscard]] const world::Targets& world_targets() const noexcept { return targets_; }
    [[nodiscard]] double mount() const noexcept { return mount_; }
    [[nodiscard]] const world::TurretGeometry& geometry() const noexcept { return geometry_; }

signals:
    void mountChanged();
    void targetsChanged();
    void shotsChanged();

private:
    void refresh();
    [[nodiscard]] bool valid(int index) const noexcept;
    void trace(double yaw_deg, double pitch_deg);

    turret::Limits limits_;
    world::TurretGeometry geometry_;
    world::Targets targets_;
    double max_mount_;
    double mount_ = 0;
    QVariantList list_;

    static constexpr std::size_t shot_slots_ = 16;
    QVariantList shots_;
    int next_shot_ = 0;
    int hits_ = 0;
    int traced_ = 0;
    std::optional<std::uint32_t> last_fired_;
};

#endif
