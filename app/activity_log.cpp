#include "activity_log.hpp"

#include <core/stats.hpp>

#include <spdlog/spdlog.h>

#include <string_view>

namespace {

constexpr std::chrono::seconds summary_period{1};

std::string_view to_string(const core::FireState state) noexcept {
    switch (state) {
    case core::FireState::Safe: return "Safe";
    case core::FireState::Armed: return "Armed";
    case core::FireState::Firing: return "Firing";
    case core::FireState::Cooldown: return "Cooldown";
    }
    return "?";
}

std::string_view to_string(const turret::LinkStatus status) noexcept {
    switch (status) {
    case turret::LinkStatus::Disconnected: return "Disconnected";
    case turret::LinkStatus::Connecting: return "Connecting";
    case turret::LinkStatus::Ready: return "Ready";
    case turret::LinkStatus::Fault: return "Fault";
    }
    return "?";
}

double to_ms(const turret::Clock::duration duration) noexcept {
    return std::chrono::duration<double, std::milli>(duration).count();
}

// min/avg/max in ms, or "-" when nothing was measured
std::string describe(const core::LatencyStats& latency) {
    if (latency.count == 0) {
        return "-";
    }
    return fmt::format("{:.1f}/{:.1f}/{:.1f} ms", to_ms(latency.min), to_ms(latency.total) / latency.count,
                       to_ms(latency.max));
}

bool same(const core::Settings& a, const core::Settings& b) noexcept {
    return a.cm_per_360 == b.cm_per_360 && a.dpi == b.dpi && a.invert_pitch == b.invert_pitch;
}

void log_settings(const core::Settings& settings) {
    spdlog::info("settings: {} cm/360 deg, {} DPI, invert pitch {}", settings.cm_per_360, settings.dpi,
                 settings.invert_pitch ? "on" : "off");
}

}

ActivityLog::ActivityLog(Pipeline& pipeline, const TurretViewModel& view_model, QObject* parent)
    : QObject(parent),
      pipeline_(pipeline),
      view_model_(view_model),
      last_summary_(std::chrono::steady_clock::now()),
      late_ticks_(pipeline.late_ticks()),
      dropped_(pipeline.dropped()),
      settings_(view_model.settings()) {
    log_settings(settings_);
    connect(&view_model, &TurretViewModel::updated, this, &ActivityLog::observe);
    timer_.setInterval(summary_period);
    connect(&timer_, &QTimer::timeout, this, &ActivityLog::summarize);
    timer_.start();
}

void ActivityLog::observe() {
    const core::Snapshot& snapshot = view_model_.snapshot();

    if (snapshot.active != active_) {
        active_ = snapshot.active;
        spdlog::info("control {}", active_ ? "on" : "off");
    }

    if (snapshot.fire != fire_) {
        const bool arming = fire_ == core::FireState::Safe || snapshot.fire == core::FireState::Safe;
        spdlog::log(arming ? spdlog::level::info : spdlog::level::debug, "fire: {} -> {}", to_string(fire_),
                    to_string(snapshot.fire));
        fire_ = snapshot.fire;
    }

    if (snapshot.state && (snapshot.state->status != status_ || snapshot.state->fault != fault_)) {
        status_ = snapshot.state->status;
        fault_ = snapshot.state->fault;
        if (*status_ == turret::LinkStatus::Fault) {
            spdlog::warn("link: Fault, {}", fault_);
        } else {
            spdlog::info("link: {}", to_string(*status_));
        }
    }

}

void ActivityLog::summarize() {
    const auto now = std::chrono::steady_clock::now();
    const double seconds = std::chrono::duration<double>(now - last_summary_).count();
    last_summary_ = now;

    if (!replay_logged_ && pipeline_.replay() && pipeline_.replay()->finished()) {
        spdlog::info("replay finished");
        replay_logged_ = true;
    }
    if (!recording_warned_ && !pipeline_.recording_ok()) {
        spdlog::warn("session recording stopped on a write error, the app goes on without it");
        recording_warned_ = true;
    }

    const core::Stats stats = pipeline_.controller().take_stats();
    const std::uint64_t late = pipeline_.late_ticks();
    const std::uint64_t dropped = pipeline_.dropped();

    spdlog::debug(
        "last {:.2f} s: {} ticks ({} late), {} commands, {} states, {} moves (|dx| {}, |dy| {} counts), "
        "{} buttons, {} wheel steps, {} events dropped, input latency {}, link latency {}",
        seconds, stats.ticks, late - late_ticks_, stats.commands, stats.states, stats.moves, stats.counts_x,
        stats.counts_y, stats.buttons, stats.wheels, dropped - dropped_, describe(stats.input_latency),
        describe(stats.link_latency));

    late_ticks_ = late;
    dropped_ = dropped;

    if (!same(view_model_.settings(), settings_)) {
        settings_ = view_model_.settings();
        log_settings(settings_);
    }
}
