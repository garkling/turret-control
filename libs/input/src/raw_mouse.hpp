#ifndef TURRET_INPUT_RAW_MOUSE_HPP
#define TURRET_INPUT_RAW_MOUSE_HPP

#include <windows.h>

#include <input/event.hpp>

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace input::detail {

/**
 * Turns RAWMOUSE records into events. Appending to the same vector merges a
 * move into the previous one if both come from the same device; a button or
 * wheel event in between keeps them apart. Absolute devices (remote desktop,
 * virtual machines) become moves by the difference to their previous point
 */
class RawMouseDecoder {
public:
    void decode(std::uint64_t device, const RAWMOUSE& mouse, Clock::time_point stamp, std::vector<Event>& out);
    void forget(std::uint64_t device);

    [[nodiscard]] bool saw_absolute() const noexcept {
        return saw_absolute_;
    }

private:
    struct Point {
        LONG x = 0;
        LONG y = 0;
    };

    [[nodiscard]] Move absolute_move(std::uint64_t device, const RAWMOUSE& mouse);

    std::unordered_map<std::uint64_t, Point> last_absolute_;
    bool saw_absolute_ = false;
};

}

#endif
