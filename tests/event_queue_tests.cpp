#include <input/source.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <thread>
#include <variant>
#include <vector>

namespace {

input::Event move_event(std::int32_t dx) {
    return {input::Clock::time_point{}, 0, input::Move{dx, 0}};
}

std::int32_t dx_of(const input::Event& event) {
    return std::get<input::Move>(event.data).dx;
}

}

TEST(EventQueue, Drain) {
    input::EventQueue queue(8);
    std::uint64_t dropped = 0;
    for (std::int32_t i = 0; i < 3; ++i) {
        input::push_or_drop(queue, move_event(i), dropped);
    }

    std::vector<std::int32_t> seen;
    EXPECT_EQ(input::drain(queue, [&](const input::Event& event) { seen.push_back(dx_of(event)); }), 3u);
    EXPECT_EQ(seen, (std::vector<std::int32_t>{0, 1, 2}));
    EXPECT_TRUE(queue.empty());
    EXPECT_EQ(dropped, 0u);
}

TEST(EventQueue, Overflow) {
    input::EventQueue queue(4);
    std::uint64_t dropped = 0;
    for (std::size_t i = 0; i < queue.capacity(); ++i) {
        EXPECT_TRUE(input::push_or_drop(queue, move_event(static_cast<std::int32_t>(i)), dropped));
    }
    EXPECT_FALSE(input::push_or_drop(queue, move_event(-1), dropped));
    EXPECT_EQ(dropped, 1u);

    std::vector<std::int32_t> seen;
    input::drain(queue, [&](const input::Event& event) { seen.push_back(dx_of(event)); });
    EXPECT_EQ(seen.size(), queue.capacity());
    EXPECT_NE(seen.back(), -1);
}

TEST(EventQueue, TwoThreads) {
    constexpr std::int32_t count = 1'000'000;
    input::EventQueue queue(input::default_queue_capacity);

    std::jthread producer([&queue] {
        for (std::int32_t i = 0; i < count; ++i) {
            while (!queue.try_push(move_event(i))) {
                std::this_thread::yield();
            }
        }
    });

    std::int32_t received = 0;
    bool ordered = true;
    while (received < count) {
        const auto taken = input::drain(queue, [&](const input::Event& event) {
            ordered = ordered && dx_of(event) == received;
            ++received;
        });
        if (taken == 0) {
            std::this_thread::yield();
        }
    }
    EXPECT_TRUE(ordered);
    EXPECT_EQ(received, count);
}
