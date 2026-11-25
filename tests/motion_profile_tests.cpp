#include <core/motion_profile.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <vector>

namespace {

constexpr double max_rate = 540;
constexpr double max_accel = 2000;
constexpr core::Seconds dt{0.01};
constexpr double eps = 1e-9;

struct Trace {
    std::vector<double> positions{0};
    std::vector<double> velocities{0};
};

void run(core::AxisProfile& axis, double target, int steps, Trace& trace) {
    for (int i = 0; i < steps; ++i) {
        trace.positions.push_back(axis.step(target, dt, max_rate, max_accel));
        trace.velocities.push_back(axis.velocity());
    }
}

void expect_accel_limit(const Trace& trace) {
    for (std::size_t i = 1; i < trace.velocities.size(); ++i) {
        EXPECT_LE(std::abs(trace.velocities[i] - trace.velocities[i - 1]), max_accel * dt.count() + eps) << i;
    }
}

}

TEST(MotionProfile, ReachesTarget) {
    core::AxisProfile axis;
    Trace trace;
    run(axis, 90, 300, trace);
    EXPECT_DOUBLE_EQ(axis.position(), 90);
    EXPECT_DOUBLE_EQ(axis.velocity(), 0);
}

TEST(MotionProfile, RateLimit) {
    core::AxisProfile axis;
    Trace trace;
    run(axis, 200, 300, trace);
    for (std::size_t i = 1; i < trace.positions.size(); ++i) {
        EXPECT_LE(std::abs(trace.velocities[i]), max_rate + eps) << i;
        EXPECT_LE(std::abs(trace.positions[i] - trace.positions[i - 1]), max_rate * dt.count() + eps) << i;
    }
    EXPECT_DOUBLE_EQ(axis.position(), 200);
}

TEST(MotionProfile, AccelLimit) {
    core::AxisProfile axis;
    Trace trace;
    run(axis, 200, 300, trace);
    expect_accel_limit(trace);
}

TEST(MotionProfile, NoOvershoot) {
    for (const double target : {0.01, 0.5, 3.0, 45.0, 200.0}) {
        core::AxisProfile axis;
        Trace trace;
        run(axis, target, 500, trace);
        for (const double position : trace.positions) {
            EXPECT_LE(position, target + eps) << target;
        }
        EXPECT_DOUBLE_EQ(axis.position(), target);
    }
}

TEST(MotionProfile, Retarget) {
    core::AxisProfile axis;
    Trace trace;
    run(axis, 90, 20, trace);
    run(axis, -30, 300, trace);
    expect_accel_limit(trace);
    EXPECT_DOUBLE_EQ(axis.position(), -30);
}

TEST(MotionProfile, LateTick) {
    core::MotionProfile profile(max_rate, max_accel);
    profile.step({90, 0}, core::Seconds{1.0});
    const double step = core::MotionProfile::max_step.count();
    EXPECT_LE(profile.setpoint().yaw_deg, max_accel * step * step + eps);
}
