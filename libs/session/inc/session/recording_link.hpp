#ifndef TURRET_SESSION_RECORDING_LINK_HPP
#define TURRET_SESSION_RECORDING_LINK_HPP

#include <session/writer.hpp>
#include <turret/contract.hpp>

#include <optional>

namespace session {

/**
 * Decorator over any transport: passes every call through unchanged and writes
 * the Capabilities from connect(), every sent Command and every polled State
 * to the session. Recording never changes what the link does
 */
class RecordingLink final : public turret::ITurretLink {
public:
    RecordingLink(ITurretLink& inner, SessionWriter& writer) noexcept;

    turret::Capabilities connect() override;
    void disconnect() noexcept override;
    void send(const turret::Command& cmd) override;
    std::optional<turret::State> poll() override;

private:
    ITurretLink& inner_;
    SessionWriter& writer_;
};

}

#endif
