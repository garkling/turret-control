#ifndef TURRET_SESSION_REPLAY_SOURCE_HPP
#define TURRET_SESSION_REPLAY_SOURCE_HPP

#include <session/reader.hpp>

#include <core/controller.hpp>
#include <input/source.hpp>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <stop_token>
#include <thread>
#include <vector>

namespace session {

/**
 * Plays a recorded session back in real time from its own thread: input events
 * go into the queue restamped with the current time, recorded activation and
 * settings go to the controller at the same offsets. Commands and states in the
 * file are skipped, the controller makes its own. At the end control is turned
 * off, so the blaster is Safe.
 */
class ReplaySource final : public input::IInputSource {
public:
    // blocks the calling thread until the deadline
    using Waiter = std::function<void(turret::Clock::time_point)>;

    ReplaySource(const Session& session, core::Controller& controller, Waiter wait);
    ~ReplaySource() override;

    ReplaySource(const ReplaySource&) = delete;
    ReplaySource& operator=(const ReplaySource&) = delete;

    // throws std::logic_error if already started
    void start(input::EventQueue& out) override;
    void stop() noexcept override;
    [[nodiscard]] std::vector<input::DeviceInfo> devices() const override;

    // from the first to the last replayed entry
    [[nodiscard]] std::chrono::microseconds duration() const noexcept { return duration_; }
    [[nodiscard]] std::chrono::microseconds position() const noexcept {
        return std::chrono::microseconds(position_.load(std::memory_order_relaxed));
    }
    [[nodiscard]] bool finished() const noexcept { return finished_.load(std::memory_order_relaxed); }
    [[nodiscard]] std::uint64_t dropped() const noexcept { return dropped_.load(std::memory_order_relaxed); }

private:
    void run(const std::stop_token& stop, input::EventQueue& out);
    bool wait_until(const std::stop_token& stop, turret::Clock::time_point deadline) const;

    std::vector<Entry> entries_;
    core::Controller& controller_;
    Waiter wait_;
    std::chrono::microseconds start_offset_{};
    std::chrono::microseconds duration_{};

    std::atomic<std::int64_t> position_{0};
    std::atomic<bool> finished_{false};
    std::atomic<std::uint64_t> dropped_{0};
    std::jthread thread_;
};

}

#endif
