#include "events.hpp"
#include "fake_link.hpp"

#include <core/controller.hpp>
#include <input/scripted_source.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <utility>
#include <vector>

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

class FakeTap final : public core::ITap {
public:
    void on_event(const input::Event& event) noexcept override { events.push_back(event); }
    void on_active(turret::Clock::time_point now, bool active) noexcept override { actives.emplace_back(now, active); }
    void on_settings(turret::Clock::time_point now, const core::Settings& settings) noexcept override {
        settings_seen.emplace_back(now, settings);
    }

    std::vector<input::Event> events;
    std::vector<std::pair<turret::Clock::time_point, bool>> actives;
    std::vector<std::pair<turret::Clock::time_point, core::Settings>> settings_seen;
};

class Tapped : public Control {
protected:
    FakeTap tap;
    core::Controller tapped{queue, link, turret::Capabilities{}, core::Settings{}, &tap};

    void tick_tapped(std::chrono::milliseconds at) { tapped.tick(t0 + at); }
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

TEST_F(Control, StatsCounts) {
    source.push(test::move(3, -4));
    source.push(test::move(-2, 1));
    source.push(test::press(MouseButton::Right));
    source.push(test::wheel(120));
    for (int i = 0; i < 4; ++i) {
        tick(i * 10ms);
    }
    const core::Stats stats = controller.take_stats();
    EXPECT_EQ(stats.ticks, 4u);
    EXPECT_EQ(stats.commands, 2u);
    EXPECT_EQ(stats.states, 1u);
    EXPECT_EQ(stats.moves, 2u);
    EXPECT_EQ(stats.buttons, 1u);
    EXPECT_EQ(stats.wheels, 1u);
    EXPECT_EQ(stats.counts_x, 5u);
    EXPECT_EQ(stats.counts_y, 5u);
}

TEST_F(Control, StatsStartOver) {
    tick(0ms);
    EXPECT_EQ(controller.take_stats().ticks, 1u);
    EXPECT_EQ(controller.take_stats().ticks, 0u);
}

TEST_F(Control, StatsLatency) {
    controller.set_active(true);
    tick(0ms);
    source.push(test::move(10, 0, t0 + 5ms));
    tick(10ms);
    tick(20ms);
    tick(30ms);
    source.push(test::move(10, 0, t0 + 32ms));
    tick(40ms);
    const core::Stats stats = controller.take_stats();
    ASSERT_EQ(stats.input_latency.count, 2u);
    EXPECT_EQ(stats.input_latency.min, 8ms);
    EXPECT_EQ(stats.input_latency.max, 15ms);
    EXPECT_EQ(stats.input_latency.total, 23ms);
}

TEST_F(Tapped, EventsWhileInactive) {
    source.push(test::move(5, 0));
    source.push(test::press(MouseButton::Left));
    tick_tapped(0ms);
    ASSERT_EQ(tap.events.size(), 2u);
    EXPECT_EQ(std::get<input::Move>(tap.events[0].data), (input::Move{5, 0}));
}

TEST_F(Tapped, ActiveChanges) {
    tick_tapped(0ms);
    tapped.set_active(true);
    tick_tapped(10ms);
    tick_tapped(20ms);
    tapped.set_active(false);
    tick_tapped(30ms);
    ASSERT_EQ(tap.actives.size(), 2u);
    EXPECT_EQ(tap.actives[0], std::make_pair(t0 + 10ms, true));
    EXPECT_EQ(tap.actives[1], std::make_pair(t0 + 30ms, false));
}

TEST_F(Tapped, SettingsFirstAndChange) {
    tick_tapped(0ms);
    tick_tapped(10ms);
    core::Settings settings;
    settings.dpi = 1600;
    tapped.set_settings(settings);
    tick_tapped(20ms);
    ASSERT_EQ(tap.settings_seen.size(), 2u);
    EXPECT_EQ(tap.settings_seen[0].first, t0);
    EXPECT_DOUBLE_EQ(tap.settings_seen[0].second.dpi, 800);
    EXPECT_EQ(tap.settings_seen[1].first, t0 + 20ms);
    EXPECT_DOUBLE_EQ(tap.settings_seen[1].second.dpi, 1600);
}
