#include <transport/sim_model.hpp>

#include <algorithm>

namespace transport {

namespace {

using Seconds = std::chrono::duration<double>;

}

SimModel::SimModel(const SimParams& params, const turret::Clock::time_point start)
    : params_(params), time_(start) {}

void SimModel::receive(const turret::Command& command, const turret::Clock::time_point sent) {
    in_flight_.push_back({sent + params_.latency, command});
}

void SimModel::advance(const turret::Clock::time_point now) {
    while (time_ + params_.physics_step <= now) {
        time_ += params_.physics_step;
        while (!in_flight_.empty() && in_flight_.front().arrives <= time_) {
            deliver(in_flight_.front().command);
            in_flight_.pop_front();
        }
        step();
    }
}

turret::State SimModel::state() const {
    return {
        .stamp = time_,
        .status = turret::LinkStatus::Ready,
        .yaw_deg = yaw_.position,
        .pitch_deg = pitch_.position,
        .yaw_rate_dps = yaw_.velocity,
        .pitch_rate_dps = pitch_.velocity,
        .last_ack_seq = command_ ? command_->seq : 0,
        .shots_fired = shots_fired_,
        .fault = {},
    };
}

void SimModel::deliver(const turret::Command& command) {
    command_ = command;
    command_time_ = time_;
    if (command.enabled) {
        pending_shots_ += command.fire_count;
    }
}

bool SimModel::active() const {
    return command_ && command_->enabled && time_ - command_time_ <= params_.watchdog;
}

void SimModel::step() {
    const bool on = active();
    const turret::Limits& limits = params_.limits;
    step_axis(yaw_, on ? command_->yaw : 0, limits.yaw_min_deg, limits.yaw_max_deg, on);
    step_axis(pitch_, on ? command_->pitch : 0, limits.pitch_min_deg, limits.pitch_max_deg, on);
    step_fire(on);
}

void SimModel::step_axis(
    Axis& axis,
    const double target,
    const double min,
    const double max,
    const bool active
) const {
    const double h = Seconds(params_.physics_step).count();
    const double tau = Seconds(params_.tau).count();
    const double max_rate = params_.limits.max_rate_dps;
    const double dv_max = params_.max_accel_dps2 * h;

    if (active) {
        const double wanted = std::clamp(
            command_->mode == turret::ControlMode::Angle
                ? params_.kp * (std::clamp(target, min, max) - axis.position)
                : target,
            -max_rate, max_rate);

        const double dv = std::clamp((wanted - axis.velocity) * h / tau, -dv_max, dv_max);
        axis.velocity = std::clamp(axis.velocity + dv, -max_rate, max_rate);
    } else {
        // the lag alone would only approach zero, a disabled drive brakes to a full stop
        axis.velocity -= std::clamp(axis.velocity, -dv_max, dv_max);
    }
    axis.position += axis.velocity * h;

    // a hard stop: the axis stays on the limit until it is driven back
    if (axis.position < min) {
        axis.position = min;
        axis.velocity = std::max(axis.velocity, 0.0);
    } else if (axis.position > max) {
        axis.position = max;
        axis.velocity = std::min(axis.velocity, 0.0);
    }
}

void SimModel::step_fire(const bool active) {
    if (!active) {
        pending_shots_ = 0;
        return;
    }
    if (pending_shots_ == 0) {
        return;
    }
    if (last_shot_ && time_ - *last_shot_ < params_.shot_interval) {
        return;
    }
    --pending_shots_;
    ++shots_fired_;
    last_shot_ = time_;
}

}
