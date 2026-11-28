#include <core/controller.hpp>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <type_traits>
#include <utility>
#include <variant>

namespace core {

namespace {

turret::Clock::duration send_period(const Settings& settings) {
    const double rate = std::max(settings.command_rate_hz, 1.0);
    return std::chrono::round<turret::Clock::duration>(Seconds(1.0 / rate));
}

}

Controller::Controller(
    input::EventQueue& events,
    turret::ITurretLink& link,
    const turret::Capabilities& capabilities,
    const Settings& settings,
    ITap* tap
) :   events_(events),
      link_(link),
      tap_(tap),
      limits_(capabilities.limits),
      reports_angle_(capabilities.reports_angle),
      settings_(settings),
      mapper_(settings, limits_),
      profile_(limits_.max_rate_dps, settings.max_accel_dps2),
      fire_(settings.min_shot_interval, limits_.max_burst),
      send_period_(send_period(settings)) {}

void Controller::set_active(bool active) {
    const std::scoped_lock lock(mutex_);
    requested_active_ = active;
}

void Controller::set_settings(const Settings& settings) {
    const std::scoped_lock lock(mutex_);
    requested_settings_ = settings;
}

Snapshot Controller::snapshot() const {
    const std::scoped_lock lock(mutex_);
    return snapshot_;
}

Stats Controller::take_stats() {
    const std::scoped_lock lock(mutex_);
    return std::exchange(stats_, Stats{});
}

void Controller::tick(turret::Clock::time_point now) {
    ++tick_stats_.ticks;
    const bool first = !last_tick_;
    poll_link(now);
    apply_requests(now, first);
    input::drain(events_, [this](const input::Event& event) {
        if (tap_) {
            tap_->on_event(event);
        }
        handle(event);
    });

    const Seconds dt = last_tick_ ? Seconds(now - *last_tick_) : Seconds::zero();
    last_tick_ = now;
    const Aim setpoint = profile_.step(mapper_.target(), dt);

    const bool allowed = active_ && state_ && state_->status == turret::LinkStatus::Ready;
    const int shots = pending_fire_ + fire_.step(now, allowed);
    pending_fire_ = static_cast<std::uint8_t>(std::min(shots, 255));

    if (now >= next_send_) {
        send(now, setpoint);
        next_send_ += send_period_;
        if (next_send_ <= now) {
            next_send_ = now + send_period_;
        }
    }
    publish(now, setpoint);
}

void Controller::poll_link(const turret::Clock::time_point now) {
    auto polled = link_.poll();
    if (!polled) {
        return;
    }
    ++tick_stats_.states;
    if (polled->last_ack_seq != last_ack_) {
        last_ack_ = polled->last_ack_seq;
        const Sent& sent = sent_[last_ack_ % sent_.size()];
        if (sent.seq == last_ack_) {
            link_latency_ = now - sent.stamp;
            tick_stats_.link_latency.add(*link_latency_);
        }
    }
    state_ = std::move(*polled);
}

void Controller::apply_requests(const turret::Clock::time_point now, const bool first) {
    std::optional<Settings> settings;
    bool active = false;
    {
        const std::scoped_lock lock(mutex_);
        settings = std::exchange(requested_settings_, std::nullopt);
        active = requested_active_;
    }

    if (settings) {
        settings_ = *settings;
        mapper_.configure(settings_);
        profile_.configure(limits_.max_rate_dps, settings_.max_accel_dps2);
        fire_.configure(settings_.min_shot_interval, limits_.max_burst);
        send_period_ = send_period(settings_);
    }
    if (tap_ && (settings || first)) {
        tap_->on_settings(now, settings_);
    }

    if (active && !active_) {
        const Aim start = reports_angle_ && state_ ? Aim{state_->yaw_deg, state_->pitch_deg} : profile_.setpoint();
        mapper_.reset(start);
        profile_.reset(mapper_.target());
    }
    if (tap_ && active != active_) {
        tap_->on_active(now, active);
    }
    active_ = active;
}

void Controller::handle(const input::Event& event) {
    std::visit(
        [&](const auto& data) {
            using T = std::decay_t<decltype(data)>;
            if constexpr (std::is_same_v<T, input::Move>) {
                ++tick_stats_.moves;
                tick_stats_.counts_x += static_cast<std::uint64_t>(std::abs(static_cast<std::int64_t>(data.dx)));
                tick_stats_.counts_y += static_cast<std::uint64_t>(std::abs(static_cast<std::int64_t>(data.dy)));
            } else if constexpr (std::is_same_v<T, input::Button>) {
                ++tick_stats_.buttons;
            } else if constexpr (std::is_same_v<T, input::Wheel>) {
                ++tick_stats_.wheels;
            }
            if constexpr (std::is_same_v<T, input::Button>) {
                // held buttons are tracked even while inactive, the fire controller keeps it Safe
                fire_.button(data);
            }
            if (!active_) {
                return;
            }
            if constexpr (std::is_same_v<T, input::Move>) {
                mapper_.move(data);
            } else if constexpr (std::is_same_v<T, input::Wheel>) {
                fire_.wheel(data);
            }
            if (!oldest_input_) {
                oldest_input_ = event.stamp;
            }
        },
        event.data);
}

void Controller::send(const turret::Clock::time_point now, const Aim setpoint) {
    ++seq_;
    link_.send(turret::Command{
        .seq = seq_,
        .stamp = now,
        .mode = turret::ControlMode::Angle,
        .yaw = setpoint.yaw_deg,
        .pitch = setpoint.pitch_deg,
        .fire_count = pending_fire_,
        .enabled = active_,
    });
    sent_[seq_ % sent_.size()] = {seq_, now};
    ++tick_stats_.commands;
    pending_fire_ = 0;
    if (oldest_input_) {
        input_latency_ = now - *oldest_input_;
        tick_stats_.input_latency.add(*input_latency_);
        oldest_input_.reset();
    }
}

void Controller::publish(const turret::Clock::time_point now, const Aim setpoint) {
    const std::scoped_lock lock(mutex_);
    snapshot_.stamp = now;
    snapshot_.target = mapper_.target();
    snapshot_.setpoint = setpoint;
    snapshot_.state = state_;
    snapshot_.fire = fire_.state();
    snapshot_.burst = fire_.burst();
    snapshot_.active = active_;
    snapshot_.input_latency = input_latency_;
    snapshot_.link_latency = link_latency_;
    stats_.merge(std::exchange(tick_stats_, Stats{}));
}

}
