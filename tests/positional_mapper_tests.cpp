#include <core/positional_mapper.hpp>

#include <gtest/gtest.h>

namespace {

// 25.4 cm at 1000 DPI: 10000 counts per 360°, 0.036° per count
core::Settings ten_thousand_per_turn() {
    core::Settings settings;
    settings.cm_per_360 = 25.4;
    settings.dpi = 1000;
    return settings;
}

turret::Limits wide_limits() {
    turret::Limits limits;
    limits.yaw_min_deg = -1000;
    limits.yaw_max_deg = 1000;
    limits.pitch_min_deg = -1000;
    limits.pitch_max_deg = 1000;
    return limits;
}

}

TEST(PositionalMapper, FullTurn) {
    core::PositionalMapper mapper(ten_thousand_per_turn(), wide_limits());
    for (int i = 0; i < 10'000; ++i) {
        mapper.move(input::Move{1, 0});
    }
    EXPECT_NEAR(mapper.target().yaw_deg, 360.0, 1e-9);
}

TEST(PositionalMapper, FractionalCounts) {
    core::PositionalMapper mapper(ten_thousand_per_turn(), wide_limits());
    for (int i = 0; i < 3; ++i) {
        mapper.move(input::Move{1, 0});
    }
    EXPECT_NEAR(mapper.target().yaw_deg, 0.108, 1e-12);
}

TEST(PositionalMapper, YawClamp) {
    const turret::Limits limits{};
    core::PositionalMapper mapper(ten_thousand_per_turn(), limits);
    mapper.move(input::Move{100'000, 0});
    EXPECT_DOUBLE_EQ(mapper.target().yaw_deg, limits.yaw_max_deg);
}

TEST(PositionalMapper, PitchUp) {
    core::PositionalMapper mapper(ten_thousand_per_turn(), wide_limits());
    mapper.move(input::Move{0, -100});
    EXPECT_NEAR(mapper.target().pitch_deg, 3.6, 1e-12);
}

TEST(PositionalMapper, PitchInvert) {
    auto settings = ten_thousand_per_turn();
    settings.invert_pitch = true;
    core::PositionalMapper mapper(settings, wide_limits());
    mapper.move(input::Move{0, -100});
    EXPECT_NEAR(mapper.target().pitch_deg, -3.6, 1e-12);
}
