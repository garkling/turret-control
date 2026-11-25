#include <core/fire_controller.hpp>

#include <algorithm>
#include <utility>

namespace core {

namespace {

constexpr int wheel_notch = 120;

}

FireController::FireController(const std::chrono::milliseconds min_interval, const int max_burst) noexcept
    : min_interval_(min_interval), max_burst_(std::max(1, max_burst)) {}

void FireController::configure(const std::chrono::milliseconds min_interval, const int max_burst) noexcept {
    min_interval_ = min_interval;
    max_burst_ = std::max(1, max_burst);
    burst_ = std::clamp(burst_, 1, max_burst_);
}

void FireController::button(const input::Button& button) noexcept {
    if (button.button == input::MouseButton::Right) {
        arm_held_ = button.pressed;
    } else if (button.button == input::MouseButton::Left) {
        trigger_held_ = button.pressed;
        if (button.pressed) {
            trigger_pressed_ = true;
        }
    }
}

void FireController::wheel(const input::Wheel& wheel) noexcept {
    wheel_rest_ += wheel.delta;
    const int notches = wheel_rest_ / wheel_notch;
    wheel_rest_ -= notches * wheel_notch;
    burst_ = std::clamp(burst_ + notches, 1, max_burst_);
}

std::uint8_t FireController::step(turret::Clock::time_point now, const bool allowed) noexcept {
    const bool pressed = std::exchange(trigger_pressed_, false);
    if (!allowed || !arm_held_) {
        state_ = FireState::Safe;
        firing_ = false;
        return 0;
    }

    // only a press made while armed starts firing, holding left before arming does nothing
    if (pressed) {
        firing_ = true;
    }
    const bool ready = !last_shot_ || now - *last_shot_ >= min_interval_;
    const bool shoot = firing_ && ready;
    if (!trigger_held_) {
        firing_ = false;
    }

    if (shoot) {
        last_shot_ = now;
        state_ = FireState::Firing;
        return static_cast<std::uint8_t>(burst_);
    }
    state_ = ready ? FireState::Armed : FireState::Cooldown;
    return 0;
}

}
