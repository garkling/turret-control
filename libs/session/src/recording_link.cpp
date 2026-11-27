#include <session/recording_link.hpp>

namespace session {

RecordingLink::RecordingLink(turret::ITurretLink& inner, SessionWriter& writer) noexcept
    : inner_(inner), writer_(writer) {}

turret::Capabilities RecordingLink::connect() {
    turret::Capabilities caps = inner_.connect();
    writer_.write(turret::Clock::now(), caps);
    return caps;
}

void RecordingLink::disconnect() noexcept {
    inner_.disconnect();
}

void RecordingLink::send(const turret::Command& cmd) {
    inner_.send(cmd);
    writer_.write(cmd);
}

std::optional<turret::State> RecordingLink::poll() {
    std::optional<turret::State> state = inner_.poll();
    if (state) {
        writer_.write(*state);
    }
    return state;
}

}
