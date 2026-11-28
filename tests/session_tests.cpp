#include "events.hpp"
#include "fake_link.hpp"

#include <session/reader.hpp>
#include <session/recording_link.hpp>
#include <session/recording_tap.hpp>
#include <session/replay_source.hpp>
#include <session/session_files.hpp>
#include <session/writer.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <thread>
#include <filesystem>
#include <fstream>
#include <string>
#include <variant>

namespace {

using namespace std::chrono_literals;

constexpr turret::Clock::time_point t0 = turret::Clock::time_point{} + 1h;

class SessionFile : public ::testing::Test {
protected:
    ~SessionFile() override {
        std::error_code ignored;
        std::filesystem::remove(path, ignored);
    }

    void write_text(const std::string& text) const {
        std::ofstream(path, std::ios::binary) << text;
    }

    std::filesystem::path path = std::filesystem::temp_directory_path() /
        ("turret_session_" + std::string(::testing::UnitTest::GetInstance()->current_test_info()->name()) + ".jsonl");
};

template <typename T>
const T& as(const session::Entry& entry) {
    const T* record = std::get_if<T>(&entry.record);
    if (!record) {
        throw std::logic_error("unexpected record type");
    }
    return *record;
}

}

TEST_F(SessionFile, RoundTrip) {
    turret::Capabilities caps;
    caps.name = "sim";
    caps.firmware = "1.0";
    caps.limits.yaw_min_deg = -200;
    caps.limits.max_burst = 3;
    caps.reports_angle = false;

    core::Settings settings;
    settings.cm_per_360 = 25.5;
    settings.invert_pitch = true;
    settings.min_shot_interval = 150ms;

    turret::Command command;
    command.seq = 7;
    command.stamp = t0 + 20ms;
    command.yaw = 12.345678901234;
    command.pitch = -3.5;
    command.fire_count = 2;
    command.enabled = true;

    turret::State state = test::ready_state(11.5, -2.25);
    state.stamp = t0 + 30ms;
    state.yaw_rate_dps = 40;
    state.last_ack_seq = 7;
    state.shots_fired = 4;
    state.fault = "none";

    {
        session::SessionWriter writer(path, t0);
        writer.write(t0, caps);
        writer.write(test::move(3, -4, t0 + 1ms));
        writer.write(test::press(input::MouseButton::X2, t0 + 2ms));
        writer.write(test::wheel(-120, t0 + 3ms));
        writer.write(t0 + 5ms, session::ActiveRecord{true});
        writer.write(t0 + 6ms, settings);
        writer.write(command);
        writer.write(state);
    }

    const session::Session read = session::read_session(path);
    EXPECT_EQ(read.version, session::format_version);
    EXPECT_FALSE(read.started.empty());
    ASSERT_EQ(read.entries.size(), 8u);

    const auto& r_caps = as<turret::Capabilities>(read.entries[0]);
    EXPECT_EQ(read.entries[0].t, 0us);
    EXPECT_EQ(r_caps.name, "sim");
    EXPECT_EQ(r_caps.firmware, "1.0");
    EXPECT_DOUBLE_EQ(r_caps.limits.yaw_min_deg, -200);
    EXPECT_EQ(r_caps.limits.max_burst, 3);
    EXPECT_FALSE(r_caps.reports_angle);

    const auto& move = as<input::Event>(read.entries[1]);
    EXPECT_EQ(read.entries[1].t, 1ms);
    EXPECT_EQ(move.stamp, turret::Clock::time_point{} + 1ms);
    EXPECT_EQ(std::get<input::Move>(move.data), (input::Move{3, -4}));
    EXPECT_EQ(std::get<input::Button>(as<input::Event>(read.entries[2]).data),
              (input::Button{input::MouseButton::X2, true}));
    EXPECT_EQ(std::get<input::Wheel>(as<input::Event>(read.entries[3]).data), (input::Wheel{-120}));

    EXPECT_TRUE(as<session::ActiveRecord>(read.entries[4]).on);

    const auto& r_settings = as<core::Settings>(read.entries[5]);
    EXPECT_DOUBLE_EQ(r_settings.cm_per_360, 25.5);
    EXPECT_TRUE(r_settings.invert_pitch);
    EXPECT_EQ(r_settings.min_shot_interval, 150ms);

    const auto& r_command = as<turret::Command>(read.entries[6]);
    EXPECT_EQ(read.entries[6].t, 20ms);
    EXPECT_EQ(r_command.seq, 7u);
    EXPECT_EQ(r_command.yaw, command.yaw);
    EXPECT_DOUBLE_EQ(r_command.pitch, -3.5);
    EXPECT_EQ(r_command.fire_count, 2);
    EXPECT_TRUE(r_command.enabled);

    const auto& r_state = as<turret::State>(read.entries[7]);
    EXPECT_EQ(read.entries[7].t, 30ms);
    EXPECT_EQ(r_state.status, turret::LinkStatus::Ready);
    EXPECT_DOUBLE_EQ(r_state.yaw_deg, 11.5);
    EXPECT_DOUBLE_EQ(r_state.pitch_deg, -2.25);
    EXPECT_DOUBLE_EQ(r_state.yaw_rate_dps, 40);
    EXPECT_EQ(r_state.last_ack_seq, 7u);
    EXPECT_EQ(r_state.shots_fired, 4u);
    EXPECT_EQ(r_state.fault, "none");
}

TEST_F(SessionFile, CutLastLine) {
    {
        session::SessionWriter writer(path, t0);
        writer.write(t0, session::ActiveRecord{true});
    }
    std::ofstream(path, std::ios::binary | std::ios::app) << R"({"t":10,"type":"comm)";
    EXPECT_EQ(session::read_session(path).entries.size(), 1u);
}

TEST_F(SessionFile, BadLine) {
    write_text("{\"type\":\"session\",\"version\":1,\"started\":\"x\"}\n"
               "{\"t\":0,\"type\":\"active\",\"on\":true}\n"
               "{\"t\":5,\"type\":\"teleport\"}\n"
               "{\"t\":6,\"type\":\"active\",\"on\":false}\n");
    try {
        (void)session::read_session(path);
        FAIL() << "no error";
    } catch (const session::SessionError& error) {
        EXPECT_NE(std::string(error.what()).find("line 3"), std::string::npos) << error.what();
    }
}

TEST_F(SessionFile, WrongVersion) {
    write_text("{\"type\":\"session\",\"version\":99,\"started\":\"x\"}\n");
    EXPECT_THROW((void)session::read_session(path), session::SessionError);
}

TEST_F(SessionFile, NotSession) {
    write_text("{\"t\":0,\"type\":\"active\",\"on\":true}\n");
    EXPECT_THROW((void)session::read_session(path), session::SessionError);
}

TEST_F(SessionFile, Missing) {
    EXPECT_THROW((void)session::read_session(path), session::SessionError);
}

TEST_F(SessionFile, InvalidUtf8) {
    turret::State state = test::ready_state();
    state.stamp = t0;
    state.fault = "bad \xC3 byte";
    {
        session::SessionWriter writer(path, t0);
        writer.write(state);
        EXPECT_TRUE(writer.good());
    }
    const auto read = session::read_session(path);
    ASSERT_EQ(read.entries.size(), 1u);
    EXPECT_NE(as<turret::State>(read.entries[0]).fault.find("bad"), std::string::npos);
}

TEST_F(SessionFile, RecordingLink) {
    test::FakeLink fake;
    {
        session::SessionWriter writer(path, turret::Clock::now());
        session::RecordingLink link(fake, writer);
        (void)link.connect();

        turret::Command command;
        command.seq = 1;
        command.stamp = turret::Clock::now();
        link.send(command);
        ASSERT_EQ(fake.sent.size(), 1u);
        EXPECT_EQ(fake.sent[0].seq, 1u);

        EXPECT_FALSE(link.poll());
        fake.next_state = test::ready_state(5, 1);
        const auto state = link.poll();
        ASSERT_TRUE(state);
        EXPECT_DOUBLE_EQ(state->yaw_deg, 5);
    }
    const auto read = session::read_session(path);
    ASSERT_EQ(read.entries.size(), 3u);
    EXPECT_TRUE(std::holds_alternative<turret::Capabilities>(read.entries[0].record));
    EXPECT_EQ(as<turret::Command>(read.entries[1]).seq, 1u);
    EXPECT_DOUBLE_EQ(as<turret::State>(read.entries[2]).yaw_deg, 5);
}

TEST_F(SessionFile, BadValueStops) {
    turret::State state = test::ready_state();
    state.stamp = t0 + 1ms;
    {
        session::SessionWriter writer(path, t0);
        writer.write(t0, session::ActiveRecord{true});
        state.status = static_cast<turret::LinkStatus>(42);
        EXPECT_NO_THROW(writer.write(state));
        EXPECT_FALSE(writer.good());
        state.status = turret::LinkStatus::Ready;
        writer.write(state);
    }
    EXPECT_EQ(session::read_session(path).entries.size(), 1u);
}

TEST_F(SessionFile, RecordingTap) {
    {
        session::SessionWriter writer(path, t0);
        session::RecordingTap tap(writer);
        tap.on_settings(t0, core::Settings{});
        tap.on_event(test::move(1, 2, t0 + 1ms));
        tap.on_active(t0 + 2ms, true);
    }
    const auto read = session::read_session(path);
    ASSERT_EQ(read.entries.size(), 3u);
    EXPECT_TRUE(std::holds_alternative<core::Settings>(read.entries[0].record));
    EXPECT_TRUE(std::holds_alternative<input::Event>(read.entries[1].record));
    EXPECT_TRUE(as<session::ActiveRecord>(read.entries[2]).on);
    EXPECT_EQ(read.entries[2].t, 2ms);
}

namespace {

class SessionDir : public ::testing::Test {
protected:
    ~SessionDir() override {
        std::error_code ignored;
        std::filesystem::remove_all(dir, ignored);
    }

    void touch(const std::string& name) const { std::ofstream(dir / name) << "x"; }

    [[nodiscard]] std::size_t count(const std::string& extension) const {
        std::size_t n = 0;
        for (const auto& entry : std::filesystem::directory_iterator(dir)) {
            n += entry.path().extension() == extension ? 1 : 0;
        }
        return n;
    }

    std::filesystem::path dir = std::filesystem::temp_directory_path() /
        ("turret_sessions_" + std::string(::testing::UnitTest::GetInstance()->current_test_info()->name()));
};

}

TEST_F(SessionDir, CreatesDir) {
    const auto path = session::new_session_file(dir / "nested", "2026-01-01_10-00-00", 20);
    EXPECT_TRUE(std::filesystem::is_directory(dir / "nested"));
    EXPECT_EQ(path, dir / "nested" / "2026-01-01_10-00-00.jsonl");
}

TEST_F(SessionDir, KeepsNewest) {
    std::filesystem::create_directories(dir);
    for (int day = 1; day <= 5; ++day) {
        touch("2026-01-0" + std::to_string(day) + "_10-00-00.jsonl");
    }
    touch("notes.txt");
    (void)session::new_session_file(dir, "2026-01-06_10-00-00", 3);
    EXPECT_EQ(count(".jsonl"), 2u);
    EXPECT_TRUE(std::filesystem::exists(dir / "2026-01-04_10-00-00.jsonl"));
    EXPECT_TRUE(std::filesystem::exists(dir / "2026-01-05_10-00-00.jsonl"));
    EXPECT_TRUE(std::filesystem::exists(dir / "notes.txt"));
}

TEST_F(SessionDir, NameTaken) {
    std::filesystem::create_directories(dir);
    touch("2026-01-01_10-00-00.jsonl");
    touch("2026-01-01_10-00-00_2.jsonl");
    EXPECT_EQ(session::new_session_file(dir, "2026-01-01_10-00-00", 20), dir / "2026-01-01_10-00-00_3.jsonl");
}

namespace {

class Replay : public ::testing::Test {
protected:
    Replay() { link.next_state = test::ready_state(); }

    static session::Entry at(std::chrono::milliseconds t, session::Record record) {
        return {std::chrono::duration_cast<std::chrono::microseconds>(t), std::move(record)};
    }

    // true once the source has played everything, false after the timeout
    static bool wait_finished(const session::ReplaySource& source, std::chrono::milliseconds timeout = 2000ms) {
        const auto until = std::chrono::steady_clock::now() + timeout;
        while (!source.finished() && std::chrono::steady_clock::now() < until) {
            std::this_thread::sleep_for(1ms);
        }
        return source.finished();
    }

    input::EventQueue queue{input::default_queue_capacity};
    test::FakeLink link;
    core::Controller controller{queue, link, turret::Capabilities{}};
    session::Session recorded;
    session::ReplaySource::Waiter sleep = [](turret::Clock::time_point deadline) {
        std::this_thread::sleep_until(deadline);
    };
};

}

TEST_F(Replay, EventsInOrder) {
    recorded.entries = {
        at(100ms, test::move(1, 0)),
        at(120ms, turret::Command{}),
        at(140ms, test::move(2, 0)),
        at(130ms, test::move(3, 0)),
    };
    session::ReplaySource source(recorded, controller, sleep);
    EXPECT_EQ(source.duration(), 40ms);
    const auto start = turret::Clock::now();
    source.start(queue);
    ASSERT_TRUE(wait_finished(source));
    EXPECT_GE(turret::Clock::now() - start, 40ms);

    std::vector<std::int32_t> dx;
    input::drain(queue, [&](const input::Event& event) { dx.push_back(std::get<input::Move>(event.data).dx); });
    EXPECT_EQ(dx, (std::vector<std::int32_t>{1, 3, 2}));
    EXPECT_EQ(source.position(), 40ms);
}

TEST_F(Replay, ActiveThenOff) {
    recorded.entries = {
        at(0ms, session::ActiveRecord{true}),
        at(300ms, test::move(1, 0)),
    };
    session::ReplaySource source(recorded, controller, sleep);
    source.start(queue);
    std::this_thread::sleep_for(100ms);
    controller.tick(turret::Clock::now());
    EXPECT_TRUE(controller.snapshot().active);

    ASSERT_TRUE(wait_finished(source));
    controller.tick(turret::Clock::now());
    EXPECT_FALSE(controller.snapshot().active);
}

TEST_F(Replay, StopInPause) {
    recorded.entries = {
        at(0ms, test::move(1, 0)),
        at(60000ms, test::move(2, 0)),
    };
    session::ReplaySource source(recorded, controller, sleep);
    source.start(queue);
    std::this_thread::sleep_for(50ms);
    const auto start = std::chrono::steady_clock::now();
    source.stop();
    EXPECT_LT(std::chrono::steady_clock::now() - start, 500ms);
    EXPECT_FALSE(source.finished());
}

TEST_F(Replay, Empty) {
    session::ReplaySource source(recorded, controller, sleep);
    EXPECT_EQ(source.duration(), 0ms);
    source.start(queue);
    EXPECT_TRUE(wait_finished(source));
}
