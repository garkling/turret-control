#ifndef TURRET_TESTS_FAKE_LINK_HPP
#define TURRET_TESTS_FAKE_LINK_HPP

#include <turret/contract.hpp>

#include <optional>
#include <utility>
#include <vector>

namespace test {

// records sent commands; poll() hands out next_state once
class FakeLink final : public turret::ITurretLink {
public:
    turret::Capabilities connect() override { return {}; }
    void disconnect() noexcept override {}
    void send(const turret::Command& cmd) override { sent.push_back(cmd); }
    std::optional<turret::State> poll() override { return std::exchange(next_state, std::nullopt); }

    std::vector<turret::Command> sent;
    std::optional<turret::State> next_state;
};

inline turret::State ready_state(double yaw_deg = 0, double pitch_deg = 0) {
    turret::State state;
    state.status = turret::LinkStatus::Ready;
    state.yaw_deg = yaw_deg;
    state.pitch_deg = pitch_deg;
    return state;
}

}

#endif
