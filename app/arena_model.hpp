#ifndef TURRET_APP_ARENA_MODEL_HPP
#define TURRET_APP_ARENA_MODEL_HPP

#include <turret/contract.hpp>
#include <world/arena.hpp>
#include <world/geometry.hpp>
#include <world/reach.hpp>

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

/**
 * Bridge from world to QML: the targets, how high each is lifted and how high the turret
 * stands. Both heights go up to where nothing in the zone can be hit any more.
 * Each target carries the pitch a shot needs to hit it and whether that pitch is within
 * the limits; the yaw it needs is its bearing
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

public:
    explicit ArenaModel(const turret::Limits& limits, QObject* parent = nullptr);

    // a free spot two metres away
    Q_INVOKABLE void addTarget();
    Q_INVOKABLE void removeTarget(int index);
    // a floor point in cm; it is moved into the zone
    Q_INVOKABLE void moveTarget(int index, double x, double z);
    // height of the ball's bottom above the floor, cm
    Q_INVOKABLE void setTargetLift(int index, double lift);

    [[nodiscard]] double mount_height() const noexcept { return mount_ * 100; }
    void set_mount_height(double cm);
    [[nodiscard]] double mount_max() const noexcept { return max_mount_ * 100; }
    [[nodiscard]] double max_lift() const noexcept { return targets_.max_lift() * 100; }
    [[nodiscard]] double zone_min() const noexcept { return targets_.zone().min_distance * 100; }
    [[nodiscard]] double zone_max() const noexcept { return targets_.zone().max_distance * 100; }
    [[nodiscard]] static int max_targets() noexcept { return static_cast<int>(world::Targets::max_count); }
    [[nodiscard]] QVariantList targets() const { return list_; }

    [[nodiscard]] const world::Targets& world_targets() const noexcept { return targets_; }
    [[nodiscard]] double mount() const noexcept { return mount_; }
    [[nodiscard]] const world::TurretGeometry& geometry() const noexcept { return geometry_; }

signals:
    void mountChanged();
    void targetsChanged();

private:
    void refresh();
    [[nodiscard]] bool valid(int index) const noexcept;

    turret::Limits limits_;
    world::TurretGeometry geometry_;
    world::Targets targets_;
    double max_mount_;
    double mount_ = 0;
    QVariantList list_;
};

#endif
