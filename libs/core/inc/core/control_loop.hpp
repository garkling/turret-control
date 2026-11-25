#ifndef TURRET_CORE_CONTROL_LOOP_HPP
#define TURRET_CORE_CONTROL_LOOP_HPP

#include <turret/contract.hpp>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <stop_token>
#include <thread>
#include <utility>

namespace core {

// blocks the calling thread until the deadline
template <typename W>
concept DeadlineWaiter = requires(W& waiter, turret::Clock::time_point deadline)
{
    waiter.wait_until(deadline);
};

/**
 * Runs tick(now) on its own thread at a fixed rate. Deadlines are counted from
 * the start, so timer error doesn't add up; after a stall longer than a period
 * the missed ticks are skipped and counted instead of run in a burst
 */
template <DeadlineWaiter W>
class ControlLoop {
public:
    using Tick = std::function<void(turret::Clock::time_point)>;

    static constexpr std::chrono::milliseconds period{10};

    ControlLoop(W& waiter, Tick tick) : waiter_(waiter), tick_(std::move(tick)) {}
    ~ControlLoop() { stop(); }

    ControlLoop(const ControlLoop&) = delete;
    ControlLoop& operator=(const ControlLoop&) = delete;

    void start() {
        if (thread_.joinable()) {
            throw std::logic_error("ControlLoop is already running");
        }
        thread_ = std::jthread(
            [this](const std::stop_token& stop) {
                run(stop);
            }
        );
    }

    void stop() noexcept {
        if (thread_.joinable()) {
            thread_.request_stop();
            thread_.join();
        }
    }

    [[nodiscard]] std::uint64_t late_ticks() const noexcept {
        return late_ticks_.load(std::memory_order_relaxed);
    }

private:
    void run(const std::stop_token& stop) {
        auto next = turret::Clock::now();
        while (!stop.stop_requested()) {
            tick_(turret::Clock::now());
            next += period;
            const auto now = turret::Clock::now();
            if (now >= next + period) {
                late_ticks_.fetch_add(1, std::memory_order_relaxed);
                next = now + period;
            }
            waiter_.wait_until(next);
        }
    }

    W& waiter_;
    Tick tick_;
    std::atomic<std::uint64_t> late_ticks_{0};
    std::jthread thread_;
};

}

#endif
