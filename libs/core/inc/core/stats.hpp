#ifndef TURRET_CORE_STATS_HPP
#define TURRET_CORE_STATS_HPP

#include <turret/contract.hpp>

#include <algorithm>
#include <cstdint>

namespace core {

struct LatencyStats {
    turret::Clock::duration min = turret::Clock::duration::max();
    turret::Clock::duration max = turret::Clock::duration::zero();
    turret::Clock::duration total = turret::Clock::duration::zero();
    std::uint32_t count = 0;

    void add(const turret::Clock::duration value) noexcept {
        min = std::min(min, value);
        max = std::max(max, value);
        total += value;
        ++count;
    }

    void merge(const LatencyStats& other) noexcept {
        min = std::min(min, other.min);
        max = std::max(max, other.max);
        total += other.total;
        count += other.count;
    }
};

struct Stats {
    std::uint32_t ticks = 0;
    std::uint32_t commands = 0;
    std::uint32_t states = 0;
    // input events, counted while inactive too
    std::uint32_t moves = 0;
    std::uint32_t buttons = 0;
    std::uint32_t wheels = 0;
    // sums of |dx| and |dy| in sensor counts
    std::uint64_t counts_x = 0;
    std::uint64_t counts_y = 0;
    LatencyStats input_latency;
    LatencyStats link_latency;

    void merge(const Stats& other) noexcept {
        ticks += other.ticks;
        commands += other.commands;
        states += other.states;
        moves += other.moves;
        buttons += other.buttons;
        wheels += other.wheels;
        counts_x += other.counts_x;
        counts_y += other.counts_y;
        input_latency.merge(other.input_latency);
        link_latency.merge(other.link_latency);
    }
};

}

#endif
