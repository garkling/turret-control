#ifndef TURRET_APP_PIPELINE_HPP
#define TURRET_APP_PIPELINE_HPP

#include <core/control_loop.hpp>
#include <core/controller.hpp>
#include <input/raw_input_source.hpp>
#include <input/source.hpp>
#include <platform/high_resolution_timer.hpp>
#include <session/recording_link.hpp>
#include <session/reader.hpp>
#include <session/recording_tap.hpp>
#include <session/replay_source.hpp>
#include <session/writer.hpp>
#include <transport/sim_turret_link.hpp>
#include <turret/contract.hpp>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>

/**
 * The whole chain from the mouse to the turret: Raw Input thread -> event queue ->
 * control loop at 100 Hz -> link.
 * The constructor connects and starts everything,
 * the destructor stops it in reverse order.
 * With a record path everything
 * the controller takes in and every command and state on the link is recorded there.
 * With a replay session the input comes from it instead of the mice, and
 * nothing is recorded
 */
class Pipeline {
public:
    struct Options {
        std::optional<std::filesystem::path> record;
        std::optional<session::Session> replay;
    };

    explicit Pipeline(const Options& options = {});
    ~Pipeline();

    Pipeline(const Pipeline&) = delete;
    Pipeline& operator=(const Pipeline&) = delete;

    [[nodiscard]] core::Controller& controller() noexcept { return controller_; }
    [[nodiscard]] const turret::Capabilities& capabilities() const noexcept { return caps_; }
    [[nodiscard]] std::uint64_t late_ticks() const noexcept { return loop_.late_ticks(); }
    [[nodiscard]] std::uint64_t dropped() const noexcept {
        return mice_ ? mice_->dropped() : replay_->dropped();
    }
    // null unless replaying
    [[nodiscard]] const session::ReplaySource* replay() const noexcept { return replay_.get(); }
    // null unless recording
    [[nodiscard]] const session::SessionWriter* recording() const noexcept { return writer_.get(); }
    // does nothing unless replaying, or if already started
    void start_replay();
    [[nodiscard]] bool recording_ok() const noexcept {
        return !writer_ || writer_->good();
    }

private:
    input::EventQueue queue_;
    // the input comes from the mice, or from replay_ below
    std::optional<input::RawInputSource> mice_;

    // one timer per thread: the simulator's physics, the replay and the control loop
    platform::HighResolutionTimer sim_timer_;
    transport::SimTurretLink sim_;

    // recording, all null without a session; declared before the controller and the loop, so it outlives them
    std::unique_ptr<session::SessionWriter> writer_;
    std::unique_ptr<session::RecordingLink> recording_;
    std::unique_ptr<session::RecordingTap> tap_;
    // the simulator, or the recording decorator over it
    turret::ITurretLink& link_;

    turret::Capabilities caps_;
    core::Controller controller_;
    // after the controller it drives, so even a half-built pipeline stops it first
    platform::HighResolutionTimer replay_timer_;
    std::unique_ptr<session::ReplaySource> replay_;
    bool replay_started_ = false;
    platform::HighResolutionTimer loop_timer_;
    core::ControlLoop<platform::HighResolutionTimer> loop_;
};

#endif
