#include <transport/sim_model.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <cstdint>

namespace {

using namespace std::chrono_literals;
using turret::Clock;

constexpr double eps = 1e-9;
const Clock::time_point t0{1s};

turret::Command angle(double yaw, double pitch = 0, std::uint8_t fire = 0) {
    return {.yaw = yaw, .pitch = pitch, .fire_count = fire, .enabled = true};
}

// the controller side: one command every 20 ms, sampling the state every physics step
class Driver {
public:
    explicit Driver(const transport::SimParams& params = {}) : model(params, t0) {}

    template <typename Check>
    void drive(turret::Command command, Clock::duration duration, Check&& check) {
        const Clock::time_point end = now + duration;
        while (now < end) {
            if (now >= next_send) {
                command.seq = ++seq;
                model.receive(command, now);
                next_send = now + 20ms;
                command.fire_count = 0;
            }
            now += model.params().physics_step;
            model.advance(now);
            check(model.state());
        }
    }

    void drive(const turret::Command& command, Clock::duration duration) {
        drive(command, duration, [](const turret::State&) {});
    }

    void idle(Clock::duration duration) {
        now += duration;
        model.advance(now);
    }

    transport::SimModel model;
    Clock::time_point now = t0;
    Clock::time_point next_send = t0;
    std::uint32_t seq = 0;
};

}

TEST(SimModel, Delay) {
    transport::SimModel model({}, t0);
    model.receive({.seq = 7, .yaw = 10, .enabled = true}, t0);
    model.advance(t0 + 19ms);
    EXPECT_EQ(model.state().last_ack_seq, 0u);
    EXPECT_DOUBLE_EQ(model.state().yaw_deg, 0);

    model.advance(t0 + 21ms);
    EXPECT_EQ(model.state().last_ack_seq, 7u);
    EXPECT_GT(model.state().yaw_rate_dps, 0);
}

TEST(SimModel, ReachesTarget) {
    Driver driver;
    driver.drive(angle(10, -5), 1s);
    const turret::State state = driver.model.state();
    EXPECT_NEAR(state.yaw_deg, 10, 0.05);
    EXPECT_NEAR(state.pitch_deg, -5, 0.05);
    EXPECT_NEAR(state.yaw_rate_dps, 0, 0.5);
}

TEST(SimModel, RateLimit) {
    Driver driver;
    const double max_rate = driver.model.params().limits.max_rate_dps;
    double peak = 0;
    driver.drive(angle(200), 1s, [&](const turret::State& state) {
        peak = std::max(peak, std::abs(state.yaw_rate_dps));
    });
    EXPECT_LE(peak, max_rate + eps);
    EXPECT_GT(peak, max_rate * 0.9);
}

TEST(SimModel, AccelLimit) {
    Driver driver;
    const transport::SimParams& params = driver.model.params();
    const double dv_max = params.max_accel_dps2 * std::chrono::duration<double>(params.physics_step).count();
    double previous = 0;
    driver.drive(angle(200), 1s, [&](const turret::State& state) {
        EXPECT_LE(std::abs(state.yaw_rate_dps - previous), dv_max + eps);
        previous = state.yaw_rate_dps;
    });
}

TEST(SimModel, Limits) {
    Driver driver;
    const turret::Limits& limits = driver.model.params().limits;
    driver.drive(angle(1000, -1000), 2s, [&](const turret::State& state) {
        EXPECT_LE(state.yaw_deg, limits.yaw_max_deg);
        EXPECT_GE(state.pitch_deg, limits.pitch_min_deg);
    });
    EXPECT_NEAR(driver.model.state().yaw_deg, limits.yaw_max_deg, 0.05);
    EXPECT_NEAR(driver.model.state().pitch_deg, limits.pitch_min_deg, 0.05);
}

TEST(SimModel, Watchdog) {
    Driver driver;
    driver.drive(angle(200), 100ms);
    EXPECT_GT(driver.model.state().yaw_rate_dps, 0);

    driver.idle(500ms);
    const double stopped = driver.model.state().yaw_deg;
    EXPECT_NEAR(driver.model.state().yaw_rate_dps, 0, eps);
    driver.idle(500ms);
    EXPECT_DOUBLE_EQ(driver.model.state().yaw_deg, stopped);
}

TEST(SimModel, Disabled) {
    Driver driver;
    turret::Command command = angle(10, 10, 3);
    command.enabled = false;
    driver.drive(command, 1s);
    EXPECT_DOUBLE_EQ(driver.model.state().yaw_deg, 0);
    EXPECT_EQ(driver.model.state().shots_fired, 0u);
    EXPECT_GT(driver.model.state().last_ack_seq, 0u);
}

TEST(SimModel, ShotInterval) {
    Driver driver;
    // the first shot lands with the command, the rest follow every shot_interval
    driver.drive(angle(0, 0, 3), 20ms + 50ms);
    EXPECT_EQ(driver.model.state().shots_fired, 1u);
    driver.drive(angle(0), 100ms);
    EXPECT_EQ(driver.model.state().shots_fired, 2u);
    driver.drive(angle(0), 100ms);
    EXPECT_EQ(driver.model.state().shots_fired, 3u);
    driver.drive(angle(0), 500ms);
    EXPECT_EQ(driver.model.state().shots_fired, 3u);
}

TEST(SimModel, WatchdogDropsShots) {
    transport::SimModel model({}, t0);
    model.receive(angle(0, 0, 5), t0);
    model.advance(t0 + 1s);
    EXPECT_EQ(model.state().shots_fired, 3u);
}

TEST(SimModel, RateMode) {
    Driver driver;
    turret::Command command{.mode = turret::ControlMode::Rate, .yaw = 30, .enabled = true};
    driver.drive(command, 1s);
    EXPECT_NEAR(driver.model.state().yaw_rate_dps, 30, 0.5);
    // about 1 s at 30 dps minus the delay and the lag
    EXPECT_NEAR(driver.model.state().yaw_deg, 30 * (1 - 0.02 - 0.04), 1);
}
