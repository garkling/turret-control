#include <transport/sim_turret_link.hpp>

#include <algorithm>
#include <chrono>
#include <utility>

namespace transport {

namespace {

turret::Clock::duration state_period(const SimParams& params) {
    const double rate = std::max(params.state_rate_hz, 1.0);
    return std::chrono::round<turret::Clock::duration>(std::chrono::duration<double>(1.0 / rate));
}

}

SimTurretLink::SimTurretLink(const SimParams& params, Waiter wait_until)
    : params_(params), wait_until_(std::move(wait_until)) {
    if (!wait_until_) {
        wait_until_ = [](const turret::Clock::time_point deadline) {
            std::this_thread::sleep_until(deadline);
        };
    }
}

SimTurretLink::~SimTurretLink() {
    disconnect();
}

turret::Capabilities SimTurretLink::connect() {
    disconnect();
    {
        const std::scoped_lock lock(mutex_);
        model_.emplace(params_, turret::Clock::now());
        fresh_.reset();
    }
    thread_ = std::jthread([this](const std::stop_token& stop) {
        run(stop);
    });

    return {
        .name = "Simulator",
        .firmware = "sim",
        .limits = params_.limits,
        .accepts_angle = true,
        .accepts_rate = true,
        .reports_angle = true,
        .state_rate_hz = params_.state_rate_hz,
    };
}

void SimTurretLink::disconnect() noexcept {
    if (thread_.joinable()) {
        thread_.request_stop();
        thread_.join();
    }
    const std::scoped_lock lock(mutex_);
    if (model_) {
        model_.reset();
        fresh_ = turret::State{.stamp = turret::Clock::now(), .status = turret::LinkStatus::Disconnected};
    }
}

void SimTurretLink::send(const turret::Command& cmd) {
    const std::scoped_lock lock(mutex_);
    if (model_) {
        model_->receive(cmd, turret::Clock::now());
    }
}

std::optional<turret::State> SimTurretLink::poll() {
    const std::scoped_lock lock(mutex_);
    return std::exchange(fresh_, std::nullopt);
}

void SimTurretLink::run(const std::stop_token& stop) {
    const turret::Clock::duration step = params_.physics_step;
    const turret::Clock::duration publish_period = state_period(params_);

    turret::Clock::time_point next = turret::Clock::now();
    turret::Clock::time_point next_publish = next;
    while (!stop.stop_requested()) {
        const turret::Clock::time_point now = turret::Clock::now();
        {
            const std::scoped_lock lock(mutex_);
            model_->advance(now);
            if (now >= next_publish) {
                fresh_ = model_->state();
                next_publish += publish_period;
                if (next_publish <= now) {
                    next_publish = now + publish_period;
                }
            }
        }

        next += step;
        if (next <= now) {
            next = now + step;
        }
        wait_until_(next);
    }
}

}
