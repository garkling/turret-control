#ifndef TURRET_TESTS_EVENTS_HPP
#define TURRET_TESTS_EVENTS_HPP

#include <input/event.hpp>

#include <cstdint>

namespace test {

inline input::Event move(std::int32_t dx, std::int32_t dy, input::Clock::time_point stamp = {}) {
    return {stamp, 0, input::Move{dx, dy}};
}

inline input::Event press(input::MouseButton button, input::Clock::time_point stamp = {}) {
    return {stamp, 0, input::Button{button, true}};
}

inline input::Event release(input::MouseButton button, input::Clock::time_point stamp = {}) {
    return {stamp, 0, input::Button{button, false}};
}

inline input::Event wheel(std::int16_t delta, input::Clock::time_point stamp = {}) {
    return {stamp, 0, input::Wheel{delta}};
}

}

#endif
