#ifndef TURRET_CORE_FIRE_CONTROLLER_HPP
#define TURRET_CORE_FIRE_CONTROLLER_HPP

#include <input/event.hpp>
#include <turret/contract.hpp>

#include <chrono>
#include <cstdint>
#include <optional>

namespace core {

enum class FireState : std::uint8_t { Safe, Armed, Firing, Cooldown };

/**
 * Blaster state machine. Holding the right button arms, a left press while
 * armed fires a burst, holding left keeps firing once per interval. Releasing
 * right, or fire not being allowed, goes back to Safe at once. The interval
 * counts from the last shot even across Safe, so re-arming can't skip it
 */
class FireController {
public:
    FireController(std::chrono::milliseconds min_interval, int max_burst) noexcept;

    void configure(std::chrono::milliseconds min_interval, int max_burst) noexcept;
    void button(const input::Button& button) noexcept;
    // 120 per notch changes the burst by one; smaller steps add up
    void wheel(const input::Wheel& wheel) noexcept;

    // shots to fire now, 0 if none
    [[nodiscard]] std::uint8_t step(turret::Clock::time_point now, bool allowed) noexcept;

    [[nodiscard]] FireState state() const noexcept { return state_; }
    [[nodiscard]] int burst() const noexcept { return burst_; }

private:
    std::chrono::milliseconds min_interval_;
    int max_burst_;
    int burst_ = 1;
    int wheel_rest_ = 0;

    bool arm_held_ = false;
    bool trigger_held_ = false;
    bool trigger_pressed_ = false;  // a press since the last step, so a click shorter than a tick counts
    bool firing_ = false;           // the trigger was pressed while armed and is still held

    FireState state_ = FireState::Safe;
    std::optional<turret::Clock::time_point> last_shot_;
};

}

#endif
