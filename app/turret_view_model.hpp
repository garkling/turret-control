#ifndef TURRET_APP_TURRET_VIEW_MODEL_HPP
#define TURRET_APP_TURRET_VIEW_MODEL_HPP

#include "cursor_capture.hpp"

#include <core/controller.hpp>
#include <core/settings.hpp>
#include <core/snapshot.hpp>
#include <turret/contract.hpp>

#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QQuickWindow>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

/**
 * Bridge from the controller to QML. Polls the Snapshot about once per frame and
 * exposes it as properties, angles are drawn from the turret's State. Settings
 * written from QML go to the controller. Activation pins the cursor, Esc or losing
 * the window focus releases it
 */
class TurretViewModel : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("created in main")

    Q_PROPERTY(QString linkName READ link_name CONSTANT)
    Q_PROPERTY(double yawMin READ yaw_min CONSTANT)
    Q_PROPERTY(double yawMax READ yaw_max CONSTANT)
    Q_PROPERTY(double pitchMin READ pitch_min CONSTANT)
    Q_PROPERTY(double pitchMax READ pitch_max CONSTANT)

    Q_PROPERTY(double yaw READ yaw NOTIFY updated)
    Q_PROPERTY(double pitch READ pitch NOTIFY updated)
    Q_PROPERTY(double targetYaw READ target_yaw NOTIFY updated)
    Q_PROPERTY(double targetPitch READ target_pitch NOTIFY updated)
    Q_PROPERTY(QString status READ status NOTIFY updated)
    Q_PROPERTY(QString fault READ fault NOTIFY updated)
    Q_PROPERTY(bool active READ active NOTIFY updated)
    Q_PROPERTY(QString fireState READ fire_state NOTIFY updated)
    Q_PROPERTY(int burst READ burst NOTIFY updated)
    Q_PROPERTY(int shots READ shots NOTIFY updated)
    // negative until measured
    Q_PROPERTY(double inputLatencyMs READ input_latency_ms NOTIFY updated)
    Q_PROPERTY(double linkLatencyMs READ link_latency_ms NOTIFY updated)

    Q_PROPERTY(double cmPer360 READ cm_per_360 WRITE set_cm_per_360 NOTIFY settingsChanged)
    Q_PROPERTY(double dpi READ dpi WRITE set_dpi NOTIFY settingsChanged)
    Q_PROPERTY(bool invertPitch READ invert_pitch WRITE set_invert_pitch NOTIFY settingsChanged)

public:
    TurretViewModel(core::Controller& controller, const turret::Capabilities& capabilities, QObject* parent = nullptr);

    // starts polling and releases control when the window loses focus
    void attach(QQuickWindow* window);

    // point is the cursor pin in window coordinates, the middle of the viewport
    Q_INVOKABLE void activate(QPointF point);
    Q_INVOKABLE void deactivate();

    // the newest snapshot, for the rest of the app
    [[nodiscard]] const core::Snapshot& snapshot() const noexcept { return snapshot_; }
    [[nodiscard]] const core::Settings& settings() const noexcept { return settings_; }

    [[nodiscard]] QString link_name() const { return link_name_; }
    [[nodiscard]] double yaw_min() const noexcept { return limits_.yaw_min_deg; }
    [[nodiscard]] double yaw_max() const noexcept { return limits_.yaw_max_deg; }
    [[nodiscard]] double pitch_min() const noexcept { return limits_.pitch_min_deg; }
    [[nodiscard]] double pitch_max() const noexcept { return limits_.pitch_max_deg; }

    [[nodiscard]] double yaw() const noexcept;
    [[nodiscard]] double pitch() const noexcept;
    [[nodiscard]] double target_yaw() const noexcept { return snapshot_.target.yaw_deg; }
    [[nodiscard]] double target_pitch() const noexcept { return snapshot_.target.pitch_deg; }
    [[nodiscard]] QString status() const;
    [[nodiscard]] QString fault() const;
    [[nodiscard]] bool active() const noexcept { return snapshot_.active; }
    [[nodiscard]] QString fire_state() const;
    [[nodiscard]] int burst() const noexcept { return snapshot_.burst; }
    [[nodiscard]] int shots() const noexcept;
    [[nodiscard]] double input_latency_ms() const noexcept;
    [[nodiscard]] double link_latency_ms() const noexcept;

    [[nodiscard]] double cm_per_360() const noexcept { return settings_.cm_per_360; }
    [[nodiscard]] double dpi() const noexcept { return settings_.dpi; }
    [[nodiscard]] bool invert_pitch() const noexcept { return settings_.invert_pitch; }
    void set_cm_per_360(double value);
    void set_dpi(double value);
    void set_invert_pitch(bool value);

signals:
    void updated();
    void settingsChanged();

private:
    void refresh();
    void apply_settings();

    core::Controller& controller_;
    turret::Limits limits_;
    QString link_name_;
    core::Settings settings_;
    core::Snapshot snapshot_;

    QPointer<QQuickWindow> window_;
    QTimer timer_;
    CursorCapture capture_;
};

#endif
