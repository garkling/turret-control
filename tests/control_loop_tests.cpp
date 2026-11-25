#include <core/control_loop.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <thread>
#include <vector>

namespace {

// returns at once and records the deadlines it was given
struct InstantWaiter {
    void wait_until(turret::Clock::time_point deadline) { deadlines.push_back(deadline); }

    std::vector<turret::Clock::time_point> deadlines;
};

static_assert(core::DeadlineWaiter<InstantWaiter>);

}

TEST(ControlLoop, FixedDeadlines) {
    InstantWaiter waiter;
    std::atomic<int> ticks{0};
    core::ControlLoop loop(waiter, [&ticks](turret::Clock::time_point) { ++ticks; });
    loop.start();
    while (ticks < 20) {
        std::this_thread::yield();
    }
    loop.stop();

    ASSERT_GE(waiter.deadlines.size(), 19u);
    for (std::size_t i = 1; i < waiter.deadlines.size(); ++i) {
        EXPECT_EQ(waiter.deadlines[i] - waiter.deadlines[i - 1], decltype(loop)::period) << i;
    }
    EXPECT_EQ(loop.late_ticks(), 0u);
}

TEST(ControlLoop, Stop) {
    InstantWaiter waiter;
    core::ControlLoop loop(waiter, [](turret::Clock::time_point) {});
    loop.start();
    loop.stop();
    loop.stop();
    loop.start();
}
