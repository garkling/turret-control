#ifndef TURRET_APP_PIPELINE_HPP
#define TURRET_APP_PIPELINE_HPP

#include <core/control_loop.hpp>
#include <core/controller.hpp>
#include <input/raw_input_source.hpp>
#include <input/source.hpp>
#include <platform/high_resolution_timer.hpp>
#include <transport/sim_turret_link.hpp>
#include <turret/contract.hpp>

#include <cstdint>

/**
 * The whole chain from the mouse to the turret: Raw Input thread -> event queue ->
 * control loop at 100 Hz -> link.
 * The constructor connects and starts everything,
 * the destructor stops it in reverse order
 */
class Pipeline {
public:
    Pipeline();
    ~Pipeline();

    Pipeline(const Pipeline&) = delete;
    Pipeline& operator=(const Pipeline&) = delete;

    [[nodiscard]] core::Controller& controller() noexcept { return controller_; }
    [[nodiscard]] const turret::Capabilities& capabilities() const noexcept { return caps_; }
    [[nodiscard]] std::uint64_t late_ticks() const noexcept { return loop_.late_ticks(); }
    [[nodiscard]] std::uint64_t dropped() const noexcept { return input_.dropped(); }

private:
    input::EventQueue queue_;
    input::RawInputSource input_;

    // one timer per thread: the simulator's physics and the control loop
    platform::HighResolutionTimer sim_timer_;
    transport::SimTurretLink link_;
    turret::Capabilities caps_;
    core::Controller controller_;
    platform::HighResolutionTimer loop_timer_;
    core::ControlLoop<platform::HighResolutionTimer> loop_;
};

#endif
