#include "link_contract.hpp"

#include <cmath>
#include <sstream>
#include <thread>

namespace contract {

using namespace std::chrono_literals;

namespace {

constexpr double angle_tolerance = 0.5;

bool close_to(const turret::State& state, const turret::Command& command, double tolerance) {
    return std::abs(state.yaw_deg - command.yaw) <= tolerance && std::abs(state.pitch_deg - command.pitch) <= tolerance;
}

bool ready(const turret::State& state) {
    return state.status == turret::LinkStatus::Ready;
}

bool never(const turret::State&) {
    return false;
}

}

std::string factory_name(const testing::TestParamInfo<LinkFactory>& info) {
    return info.param.name;
}

std::string describe(const std::optional<turret::State>& state) {
    if (!state) {
        return "no state";
    }
    std::ostringstream out;
    out << "status " << static_cast<int>(state->status) << ", yaw " << state->yaw_deg << ", pitch "
               << state->pitch_deg << ", ack " << state->last_ack_seq << ", shots " << state->shots_fired
               << ", fault '" << state->fault << "'";
    return out.str();
}

void LinkContract::SetUp() {
    link_ = GetParam().make();
    if (!link_) {
        GTEST_SKIP() << GetParam().name << " is not configured";
    }
}

void LinkContract::TearDown() {
    if (link_) {
        link_->disconnect();
    }
}

void LinkContract::connect_ready() {
    caps_ = link_->connect();
    ASSERT_TRUE(drive({}, ready, 1s)) << describe(last_);
}

bool LinkContract::drive(turret::Command command, const Done& done, const Clock::duration timeout) {
    const Clock::time_point deadline = Clock::now() + timeout;
    Clock::time_point next_send = Clock::now();
    while (Clock::now() < deadline) {
        const Clock::time_point now = Clock::now();
        if (now >= next_send) {
            command.seq = ++seq_;
            command.stamp = now;
            link_->send(command);
            command.fire_count = 0;
            next_send += send_period;
        }
        if (auto state = link_->poll()) {
            last_ = std::move(state);
            if (done(*last_)) {
                return true;
            }
        }
        std::this_thread::sleep_for(1ms);
    }
    return false;
}

bool LinkContract::wait(const Done& done, const Clock::duration timeout) {
    const Clock::time_point deadline = Clock::now() + timeout;
    while (Clock::now() < deadline) {
        if (auto state = link_->poll()) {
            last_ = std::move(state);
            if (done(*last_)) {
                return true;
            }
        }
        std::this_thread::sleep_for(1ms);
    }
    return false;
}

turret::Command LinkContract::nearby(const double degrees) const {
    const turret::Limits& limits = caps_.limits;
    const auto toward_middle = [degrees](double value, double min, double max) {
        return value + (value < (min + max) / 2 ? degrees : -degrees);
    };
    return {
        .mode = turret::ControlMode::Angle,
        .yaw = toward_middle(last_->yaw_deg, limits.yaw_min_deg, limits.yaw_max_deg),
        .pitch = toward_middle(last_->pitch_deg, limits.pitch_min_deg, limits.pitch_max_deg),
        .enabled = true,
    };
}

TEST_P(LinkContract, Caps) {
    const turret::Capabilities caps = link_->connect();
    EXPECT_FALSE(caps.name.empty());
    EXPECT_LT(caps.limits.yaw_min_deg, caps.limits.yaw_max_deg);
    EXPECT_LT(caps.limits.pitch_min_deg, caps.limits.pitch_max_deg);
    EXPECT_GT(caps.limits.max_rate_dps, 0);
    EXPECT_GE(caps.limits.max_burst, 1);
    EXPECT_GT(caps.state_rate_hz, 0);
    EXPECT_TRUE(caps.accepts_angle || caps.accepts_rate);
}

TEST_P(LinkContract, Ready) {
    connect_ready();
}

TEST_P(LinkContract, Ack) {
    ASSERT_NO_FATAL_FAILURE(connect_ready());
    for (int i = 0; i < 5; ++i) {
        link_->send({.seq = ++seq_, .stamp = Clock::now()});
    }
    const std::uint32_t last = seq_;
    EXPECT_TRUE(wait([last](const turret::State& state) { return state.last_ack_seq == last; }, 1s)) << describe(last_);
}

TEST_P(LinkContract, ReachesAngle) {
    ASSERT_NO_FATAL_FAILURE(connect_ready());
    if (!caps_.reports_angle) {
        GTEST_SKIP() << "the turret doesn't report its angle";
    }
    const turret::Command target = nearby(5);
    EXPECT_TRUE(drive(target, [&](const turret::State& state) { return close_to(state, target, angle_tolerance); }, 3s))
        << describe(last_);
}

TEST_P(LinkContract, Disabled) {
    ASSERT_NO_FATAL_FAILURE(connect_ready());
    if (!caps_.reports_angle) {
        GTEST_SKIP() << "the turret doesn't report its angle";
    }
    const turret::State start = *last_;
    turret::Command target = nearby(5);
    target.enabled = false;
    target.fire_count = 1;

    drive(target, never, 500ms);
    ASSERT_TRUE(last_);
    EXPECT_NEAR(last_->yaw_deg, start.yaw_deg, 0.2);
    EXPECT_NEAR(last_->pitch_deg, start.pitch_deg, 0.2);
    EXPECT_EQ(last_->shots_fired, start.shots_fired);
}

TEST_P(LinkContract, Fires) {
    if (!GetParam().can_fire) {
        GTEST_SKIP() << "firing is off for " << GetParam().name;
    }
    ASSERT_NO_FATAL_FAILURE(connect_ready());
    // hold still: at the current angle, or with zero rate when the angle is unknown
    turret::Command command;
    if (caps_.reports_angle) {
        command = nearby(0);
    } else if (caps_.accepts_rate) {
        command = {.mode = turret::ControlMode::Rate, .enabled = true};
    } else {
        GTEST_SKIP() << "can't hold still without the angle or rate mode";
    }
    command.fire_count = 2;
    const std::uint32_t before = last_->shots_fired;
    EXPECT_TRUE(drive(command, [before](const turret::State& state) { return state.shots_fired == before + 2; }, 2s))
        << describe(last_);
}

TEST_P(LinkContract, Watchdog) {
    ASSERT_NO_FATAL_FAILURE(connect_ready());
    if (!caps_.reports_angle) {
        GTEST_SKIP() << "the turret doesn't report its angle";
    }
    // start moving towards a far target, then go silent
    drive(nearby(30), never, 100ms);

    wait(never, 500ms);
    const turret::State stopped = *last_;
    wait(never, 300ms);
    EXPECT_NEAR(last_->yaw_deg, stopped.yaw_deg, 0.1) << describe(last_);
    EXPECT_NEAR(last_->pitch_deg, stopped.pitch_deg, 0.1) << describe(last_);
}

TEST_P(LinkContract, Reconnect) {
    ASSERT_NO_FATAL_FAILURE(connect_ready());
    link_->disconnect();
    ASSERT_NO_FATAL_FAILURE(connect_ready());
}

}
