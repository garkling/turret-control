#ifndef TURRET_SESSION_RECORDING_TAP_HPP
#define TURRET_SESSION_RECORDING_TAP_HPP

#include <core/tap.hpp>
#include <session/writer.hpp>

namespace session {

// writes what the controller takes in (input, activation, settings) to the session
class RecordingTap final : public core::ITap {
public:
    explicit RecordingTap(SessionWriter& writer) noexcept : writer_(writer) {}

    void on_event(const input::Event& event) noexcept override { writer_.write(event); }
    void on_active(const turret::Clock::time_point now, const bool active) noexcept override {
        writer_.write(now, ActiveRecord{active});
    }
    void on_settings(const turret::Clock::time_point now, const core::Settings& settings) noexcept override {
        writer_.write(now, settings);
    }

private:
    SessionWriter& writer_;
};

}

#endif
