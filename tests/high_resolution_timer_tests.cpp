#include <core/control_loop.hpp>
#include <platform/high_resolution_timer.hpp>

#include <gtest/gtest.h>

#include <chrono>

namespace {

using namespace std::chrono_literals;
using std::chrono::steady_clock;

static_assert(core::DeadlineWaiter<platform::HighResolutionTimer>);

}

// with the default ~15.6 ms system tick, 100 waits of 10 ms would take ~1.56 s
TEST(HighResolutionTimer, Period) {
    platform::HighResolutionTimer timer;
    const auto start = steady_clock::now();
    auto next = start;
    for (int i = 0; i < 100; ++i) {
        next += 10ms;
        timer.wait_until(next);
    }
    const auto elapsed = steady_clock::now() - start;
    EXPECT_GE(elapsed, 990ms);
    EXPECT_LT(elapsed, 1100ms);
}

TEST(HighResolutionTimer, PastDeadline) {
    platform::HighResolutionTimer timer;
    const auto start = steady_clock::now();
    timer.wait_until(start - 1s);
    EXPECT_LT(steady_clock::now() - start, 1ms);
}
