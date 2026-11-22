#ifndef TURRET_INPUT_EVENT_HPP
#define TURRET_INPUT_EVENT_HPP

#include <chrono>
#include <cstdint>
#include <string>
#include <variant>

namespace input {

using Clock = std::chrono::steady_clock;

enum class MouseButton : std::uint8_t { Left, Right, Middle, X1, X2 };

// sensor counts, x+ right, y+ towards the user
struct Move {
    std::int32_t dx = 0;
    std::int32_t dy = 0;

    bool operator==(const Move&) const = default;
};

struct Button {
    MouseButton button = MouseButton::Left;
    bool pressed = false;

    bool operator==(const Button&) const = default;
};

// 120 per notch, free-spinning wheels send smaller steps
struct Wheel {
    std::int16_t delta = 0;

    bool operator==(const Wheel&) const = default;
};

struct Event {
    Clock::time_point stamp{};
    std::uint64_t device = 0;
    std::variant<Move, Button, Wheel> data;
};

struct DeviceInfo {
    std::uint64_t id = 0;
    std::string name;
};

}

#endif
