#include "turret_view_model.hpp"

#include <chrono>

namespace {

// ~60 Hz
constexpr std::chrono::milliseconds refresh_period{15};

double to_ms(const std::optional<turret::Clock::duration>& duration) {
    return duration ? std::chrono::duration<double, std::milli>(*duration).count() : -1.0;
}

}

TurretViewModel::TurretViewModel(
    core::Controller& controller,
    const turret::Capabilities& capabilities,
    const session::ReplaySource* replay,
    const session::SessionWriter* recording,
    QObject* parent
)
    : QObject(parent),
      controller_(controller),
      replay_(replay),
      recording_(recording),
      limits_(capabilities.limits),
      link_name_(QString::fromStdString(capabilities.name)) {
    timer_.setTimerType(Qt::PreciseTimer);
    timer_.setInterval(refresh_period);
    connect(&timer_, &QTimer::timeout, this, &TurretViewModel::refresh);
}

void TurretViewModel::attach(QQuickWindow* window) {
    window_ = window;
    connect(window, &QWindow::activeChanged, this, [this] {
        if (window_ && !window_->isActive()) {
            deactivate();
        }
    });
    timer_.start();
}

void TurretViewModel::activate(const QPointF point) {
    if (replay_ || !window_ || !window_->isActive()) {
        return;
    }
    capture_.lock(*window_, point);
    controller_.set_active(true);
}

void TurretViewModel::deactivate() {
    if (replay_) {
        return;
    }
    capture_.release();
    controller_.set_active(false);
}

double TurretViewModel::yaw() const noexcept {
    return snapshot_.state ? snapshot_.state->yaw_deg : 0.0;
}

double TurretViewModel::pitch() const noexcept {
    return snapshot_.state ? snapshot_.state->pitch_deg : 0.0;
}

QString TurretViewModel::status() const {
    if (!snapshot_.state) {
        return QStringLiteral("No state");
    }
    switch (snapshot_.state->status) {
    case turret::LinkStatus::Disconnected: return QStringLiteral("Disconnected");
    case turret::LinkStatus::Connecting: return QStringLiteral("Connecting");
    case turret::LinkStatus::Ready: return QStringLiteral("Ready");
    case turret::LinkStatus::Fault: return QStringLiteral("Fault");
    }
    return {};
}

QString TurretViewModel::fault() const {
    return snapshot_.state ? QString::fromStdString(snapshot_.state->fault) : QString();
}

QString TurretViewModel::fire_state() const {
    switch (snapshot_.fire) {
    case core::FireState::Safe: return QStringLiteral("Safe");
    case core::FireState::Armed: return QStringLiteral("Armed");
    case core::FireState::Firing: return QStringLiteral("Firing");
    case core::FireState::Cooldown: return QStringLiteral("Cooldown");
    }
    return {};
}

int TurretViewModel::shots() const noexcept {
    return snapshot_.state ? static_cast<int>(snapshot_.state->shots_fired) : 0;
}

double TurretViewModel::input_latency_ms() const noexcept {
    return to_ms(snapshot_.input_latency);
}

double TurretViewModel::link_latency_ms() const noexcept {
    return to_ms(snapshot_.link_latency);
}

void TurretViewModel::set_cm_per_360(const double value) {
    // the recording sets them while replaying
    if (replay_) {
        return;
    }
    if (value > 0 && value != settings_.cm_per_360) {
        settings_.cm_per_360 = value;
        apply_settings();
    }
}

void TurretViewModel::set_dpi(const double value) {
    // the recording sets them while replaying
    if (replay_) {
        return;
    }
    if (value > 0 && value != settings_.dpi) {
        settings_.dpi = value;
        apply_settings();
    }
}

void TurretViewModel::set_invert_pitch(const bool value) {
    // the recording sets them while replaying
    if (replay_) {
        return;
    }
    if (value != settings_.invert_pitch) {
        settings_.invert_pitch = value;
        apply_settings();
    }
}

void TurretViewModel::refresh() {
    snapshot_ = controller_.snapshot();
    emit updated();
}

double TurretViewModel::replay_position() const noexcept {
    return replay_ ? std::chrono::duration<double>(replay_->position()).count() : 0.0;
}

double TurretViewModel::replay_duration() const noexcept {
    return replay_ ? std::chrono::duration<double>(replay_->duration()).count() : 0.0;
}

double TurretViewModel::recording_seconds() const noexcept {
    return recording_ ? std::chrono::duration<double>(turret::Clock::now() - recording_->start()).count() : 0.0;
}

void TurretViewModel::apply_settings() {
    controller_.set_settings(settings_);
    emit settingsChanged();
}
