#include "raw_mouse.hpp"

namespace input::detail {

namespace {

struct ButtonFlags {
    USHORT down;
    USHORT up;
    MouseButton button;
};

constexpr ButtonFlags button_flags[] = {
    {RI_MOUSE_LEFT_BUTTON_DOWN, RI_MOUSE_LEFT_BUTTON_UP, MouseButton::Left},
    {RI_MOUSE_RIGHT_BUTTON_DOWN, RI_MOUSE_RIGHT_BUTTON_UP, MouseButton::Right},
    {RI_MOUSE_MIDDLE_BUTTON_DOWN, RI_MOUSE_MIDDLE_BUTTON_UP, MouseButton::Middle},
    {RI_MOUSE_BUTTON_4_DOWN, RI_MOUSE_BUTTON_4_UP, MouseButton::X1},
    {RI_MOUSE_BUTTON_5_DOWN, RI_MOUSE_BUTTON_5_UP, MouseButton::X2},
};

void append_move(const std::uint64_t device, Move move, const Clock::time_point stamp, std::vector<Event>& out) {
    if (!out.empty() && out.back().device == device) {
        if (auto* previous = std::get_if<Move>(&out.back().data)) {
            previous->dx += move.dx;
            previous->dy += move.dy;
            return;
        }
    }
    out.push_back(Event{stamp, device, move});
}

}

void RawMouseDecoder::decode(
    const std::uint64_t device,
    const RAWMOUSE& mouse,
    const Clock::time_point stamp,
    std::vector<Event>& out
) {
    // with MOUSE_ATTRIBUTES_CHANGED the coordinates carry no motion
    if ((mouse.usFlags & MOUSE_ATTRIBUTES_CHANGED) == 0) {
        const Move move = (mouse.usFlags & MOUSE_MOVE_ABSOLUTE) != 0
                              ? absolute_move(device, mouse)
                              : Move{static_cast<std::int32_t>(mouse.lLastX), static_cast<std::int32_t>(mouse.lLastY)};
        if (move.dx != 0 || move.dy != 0) {
            append_move(device, move, stamp, out);
        }
    }

    for (const auto& flags : button_flags) {
        if ((mouse.usButtonFlags & flags.down) != 0) {
            out.push_back(Event{stamp, device, Button{flags.button, true}});
        }
        if ((mouse.usButtonFlags & flags.up) != 0) {
            out.push_back(Event{stamp, device, Button{flags.button, false}});
        }
    }

    if ((mouse.usButtonFlags & RI_MOUSE_WHEEL) != 0) {
        const auto delta = static_cast<std::int16_t>(mouse.usButtonData);
        out.push_back(Event{stamp, device, Wheel{delta}});
    }
}

void RawMouseDecoder::forget(const std::uint64_t device) {
    last_absolute_.erase(device);
}

Move RawMouseDecoder::absolute_move(const std::uint64_t device, const RAWMOUSE& mouse) {
    saw_absolute_ = true;
    const Point current{mouse.lLastX, mouse.lLastY};
    const auto [it, first] = last_absolute_.try_emplace(device, current);
    if (first) {
        return {};
    }
    const Move move{static_cast<std::int32_t>(current.x - it->second.x),
                    static_cast<std::int32_t>(current.y - it->second.y)};
    it->second = current;
    return move;
}

}
