#include <core/limits.hpp>

#include <gtest/gtest.h>

namespace {

const turret::Limits limits{};

}

TEST(ClampToLimits, Inside) {
    const auto aim = core::clamp_to_limits({10.0, 5.0}, limits);
    EXPECT_DOUBLE_EQ(aim.yaw_deg, 10.0);
    EXPECT_DOUBLE_EQ(aim.pitch_deg, 5.0);
}

TEST(ClampToLimits, YawAboveMax) {
    const auto aim = core::clamp_to_limits({300.0, 0.0}, limits);
    EXPECT_DOUBLE_EQ(aim.yaw_deg, limits.yaw_max_deg);
}

TEST(ClampToLimits, PitchBelowMin) {
    const auto aim = core::clamp_to_limits({0.0, -40.0}, limits);
    EXPECT_DOUBLE_EQ(aim.pitch_deg, limits.pitch_min_deg);
}
