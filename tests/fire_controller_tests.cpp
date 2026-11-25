#include <core/fire_controller.hpp>

#include <gtest/gtest.h>

#include <chrono>

namespace {

using namespace std::chrono_literals;
using input::MouseButton;

const turret::Clock::time_point t0{};

input::Button press(MouseButton button) {
    return {button, true};
}

input::Button release(MouseButton button) {
    return {button, false};
}

class Fire : public ::testing::Test {
protected:
    void arm() { fire.button(press(MouseButton::Right)); }
    void click() {
        fire.button(press(MouseButton::Left));
        fire.button(release(MouseButton::Left));
    }

    core::FireController fire{200ms, 5};
};

}

TEST_F(Fire, SafeIgnoresFire) {
    click();
    EXPECT_EQ(fire.step(t0, true), 0);
    EXPECT_EQ(fire.state(), core::FireState::Safe);
}

TEST_F(Fire, ArmedFires) {
    arm();
    EXPECT_EQ(fire.step(t0, true), 0);
    EXPECT_EQ(fire.state(), core::FireState::Armed);
    click();
    EXPECT_EQ(fire.step(t0 + 10ms, true), 1);
    EXPECT_EQ(fire.state(), core::FireState::Firing);
}

TEST_F(Fire, Burst) {
    fire.wheel({120});
    fire.wheel({120});
    arm();
    click();
    EXPECT_EQ(fire.step(t0, true), 3);
}

TEST_F(Fire, BurstClamp) {
    fire.wheel({-120});
    EXPECT_EQ(fire.burst(), 1);
    for (int i = 0; i < 10; ++i) {
        fire.wheel({120});
    }
    EXPECT_EQ(fire.burst(), 5);
}

TEST_F(Fire, FineWheel) {
    fire.wheel({40});
    fire.wheel({40});
    EXPECT_EQ(fire.burst(), 1);
    fire.wheel({40});
    EXPECT_EQ(fire.burst(), 2);
}

TEST_F(Fire, Cooldown) {
    arm();
    click();
    EXPECT_EQ(fire.step(t0, true), 1);
    click();
    EXPECT_EQ(fire.step(t0 + 100ms, true), 0);
    EXPECT_EQ(fire.state(), core::FireState::Cooldown);
    EXPECT_EQ(fire.step(t0 + 200ms, true), 0);
    EXPECT_EQ(fire.state(), core::FireState::Armed);
}

TEST_F(Fire, AutoFire) {
    arm();
    fire.button(press(MouseButton::Left));
    EXPECT_EQ(fire.step(t0, true), 1);
    EXPECT_EQ(fire.step(t0 + 100ms, true), 0);
    EXPECT_EQ(fire.step(t0 + 200ms, true), 1);
    EXPECT_EQ(fire.step(t0 + 400ms, true), 1);
}

TEST_F(Fire, Disarm) {
    arm();
    fire.button(press(MouseButton::Left));
    EXPECT_EQ(fire.step(t0, true), 1);
    fire.button(release(MouseButton::Right));
    EXPECT_EQ(fire.step(t0 + 300ms, true), 0);
    EXPECT_EQ(fire.state(), core::FireState::Safe);
}

TEST_F(Fire, NotReady) {
    arm();
    click();
    EXPECT_EQ(fire.step(t0, false), 0);
    EXPECT_EQ(fire.state(), core::FireState::Safe);
}

TEST_F(Fire, TriggerBeforeArm) {
    fire.button(press(MouseButton::Left));
    EXPECT_EQ(fire.step(t0, true), 0);
    arm();
    EXPECT_EQ(fire.step(t0 + 10ms, true), 0);
}

TEST_F(Fire, RearmKeepsCooldown) {
    arm();
    click();
    EXPECT_EQ(fire.step(t0, true), 1);
    fire.button(release(MouseButton::Right));
    EXPECT_EQ(fire.step(t0 + 50ms, true), 0);
    arm();
    click();
    EXPECT_EQ(fire.step(t0 + 100ms, true), 0);
    EXPECT_EQ(fire.state(), core::FireState::Cooldown);
}
