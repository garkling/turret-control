#ifndef TURRET_CORE_TAP_HPP
#define TURRET_CORE_TAP_HPP

#include <core/settings.hpp>
#include <input/event.hpp>
#include <turret/contract.hpp>

namespace core {

/**
 * Sees everything the controller takes in besides the link: every input event
 * (also while inactive), control turning on and off, and the settings.
 * Together with the link states that is enough to replay a session.
 * Called on the control thread inside tick()
 */
class ITap {
public:
    virtual ~ITap() = default;
    virtual void on_event(const input::Event& event) noexcept = 0;
    virtual void on_active(turret::Clock::time_point now, bool active) noexcept = 0;
    virtual void on_settings(turret::Clock::time_point now, const Settings& settings) noexcept = 0;
};

}

#endif
