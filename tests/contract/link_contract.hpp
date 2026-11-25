#ifndef TURRET_TESTS_LINK_CONTRACT_HPP
#define TURRET_TESTS_LINK_CONTRACT_HPP

#include <turret/contract.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace contract {

/**
 * One transport under the contract tests. Each transport instantiates the suite
 * in its own file:
 *   INSTANTIATE_TEST_SUITE_P(Can, LinkContract, testing::Values(LinkFactory{...}), factory_name);
 */
struct LinkFactory {
    std::string name;
    std::function<std::unique_ptr<turret::ITurretLink>()> make;
    // off on hardware by default
    bool can_fire = false;
};

std::string factory_name(const testing::TestParamInfo<LinkFactory>& info);

// black-box checks of what ITurretLink promises; movements stay a few degrees from the start angle
class LinkContract : public testing::TestWithParam<LinkFactory> {
protected:
    using Clock = turret::Clock;
    using Done = std::function<bool(const turret::State&)>;

    static constexpr std::chrono::milliseconds send_period{20};

    void SetUp() override;
    void TearDown() override;

    // connects and waits for Ready while sending disabled commands
    void connect_ready();

    // sends command every send_period with a new seq while polling, until done(state) or the timeout
    // last_ keeps the newest state
    bool drive(turret::Command command, const Done& done, Clock::duration timeout);
    // polls without sending
    bool wait(const Done& done, Clock::duration timeout);

    // a target a few degrees from the current angle, towards the middle of the range
    [[nodiscard]] turret::Command nearby(double degrees) const;

    std::unique_ptr<turret::ITurretLink> link_;
    turret::Capabilities caps_;
    std::optional<turret::State> last_;
    std::uint32_t seq_ = 0;
};

// for failure messages
std::string describe(const std::optional<turret::State>& state);

}

#endif
