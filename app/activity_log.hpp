#ifndef TURRET_APP_ACTIVITY_LOG_HPP
#define TURRET_APP_ACTIVITY_LOG_HPP

#include "pipeline.hpp"
#include "turret_view_model.hpp"

#include <core/fire_controller.hpp>
#include <core/settings.hpp>
#include <turret/contract.hpp>

#include <QObject>
#include <QTimer>

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>

/**
 * Writes what happens to the log: control on/off, fire state and link status as they change
 * Once a second writes the settings if they changed, a warning if session recording broke and a debug summary
 * of the control loop and the input
 */
class ActivityLog : public QObject {
    Q_OBJECT

public:
    ActivityLog(Pipeline& pipeline, const TurretViewModel& view_model, QObject* parent = nullptr);

private:
    void observe();
    void summarize();

    Pipeline& pipeline_;
    const TurretViewModel& view_model_;
    QTimer timer_;

    std::chrono::steady_clock::time_point last_summary_;
    std::uint64_t late_ticks_ = 0;
    std::uint64_t dropped_ = 0;
    bool recording_warned_ = false;
    bool replay_logged_ = false;

    bool active_ = false;
    core::FireState fire_ = core::FireState::Safe;
    std::optional<turret::LinkStatus> status_;
    std::string fault_;
    core::Settings settings_;
};

#endif
