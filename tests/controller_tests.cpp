#include "events.hpp"
#include "fake_link.hpp"

#include <core/controller.hpp>
#include <input/scripted_source.hpp>

#include <gtest/gtest.h>

#include <chrono>

namespace {

using namespace std::chrono_literals;
using input::MouseButton;

const turret::Clock::time_point t0{};

class Control : public ::testing::Test {
protected:
    Control() {
        source.start(queue);
        link.next_state = test::ready_state();
    }

    void tick(std::chrono::milliseconds at) { controller.tick(t0 + at); }

    input::EventQueue queue{input::default_queue_capacity};
    input::ScriptedSource source;
    test::FakeLink link;
    core::Controller controller{queue, link, turret::Capabilities{}};
};

}

TEST_F(Control, SendRate) {
    for (int i = 0; i < 100; ++i) {
        tick(i * 10ms);
    }
    EXPECT_EQ(link.sent.size(), 50u);
}

TEST_F(Control, SeqIncrements) {
    for (int i = 0; i < 6; ++i) {
        tick(i * 10ms);
    }
    ASSERT_EQ(link.sent.size(), 3u);
    EXPECT_EQ(link.sent[0].seq, 1u);
    EXPECT_EQ(link.sent[1].seq, 2u);
    EXPECT_EQ(link.sent[2].seq, 3u);
}

TEST_F(Control, PendingFire) {
    controller.set_active(true);
    tick(0ms);
    source.push(test::press(MouseButton::Right));
    source.push(test::press(MouseButton::Left));
    tick(10ms);
    EXPECT_EQ(controller.snapshot().fire, core::FireState::Firing);
    EXPECT_EQ(link.sent.size(), 1u);
    tick(20ms);
    tick(30ms);
    tick(40ms);
    ASSERT_EQ(link.sent.size(), 3u);
    EXPECT_EQ(link.sent[1].fire_count, 1);
    EXPECT_EQ(link.sent[2].fire_count, 0);
}

TEST_F(Control, DrawsState) {
    link.next_state = test::ready_state(12, 3);
    tick(0ms);
    const auto snapshot = controller.snapshot();
    ASSERT_TRUE(snapshot.state);
    EXPECT_DOUBLE_EQ(snapshot.state->yaw_deg, 12);
    EXPECT_DOUBLE_EQ(snapshot.setpoint.yaw_deg, 0);
    EXPECT_DOUBLE_EQ(link.sent[0].yaw, 0);
}

TEST_F(Control, Inactive) {
    source.push(test::move(1000, 0));
    source.push(test::press(MouseButton::Right));
    source.push(test::press(MouseButton::Left));
    for (int i = 0; i < 10; ++i) {
        tick(i * 10ms);
    }
    EXPECT_DOUBLE_EQ(controller.snapshot().target.yaw_deg, 0);
    for (const auto& command : link.sent) {
        EXPECT_FALSE(command.enabled);
        EXPECT_EQ(command.fire_count, 0);
    }
}

TEST_F(Control, NoJumpOnActivate) {
    link.next_state = test::ready_state(40, 5);
    controller.set_active(true);
    tick(0ms);
    ASSERT_EQ(link.sent.size(), 1u);
    EXPECT_DOUBLE_EQ(link.sent[0].yaw, 40);
    EXPECT_DOUBLE_EQ(link.sent[0].pitch, 5);
    EXPECT_TRUE(link.sent[0].enabled);
}

TEST_F(Control, InputLatency) {
    controller.set_active(true);
    tick(0ms);
    source.push(test::move(10, 0, t0 + 5ms));
    tick(10ms);
    tick(20ms);
    EXPECT_EQ(controller.snapshot().input_latency, 15ms);
    EXPECT_GT(controller.snapshot().target.yaw_deg, 0);
}

TEST_F(Control, AckLatency) {
    tick(0ms);
    auto state = test::ready_state();
    state.last_ack_seq = 1;
    link.next_state = state;
    tick(30ms);
    EXPECT_EQ(controller.snapshot().link_latency, 30ms);
}
