#include <world/aim.hpp>
#include <world/arena.hpp>
#include <world/geometry.hpp>
#include <world/reach.hpp>
#include <world/shot.hpp>

#include <turret/contract.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>
#include <vector>

namespace {

constexpr double eps = 1e-9;
const world::TurretGeometry geometry{};
const turret::Limits limits{};

std::vector<world::Target> one_target(const world::Vec3& floor_point) {
    world::Targets targets;
    targets.add(floor_point);
    return targets.all();
}

}

TEST(World, MuzzleLevel) {
    const world::Vec3 m = world::muzzle(geometry, 0, 0, 0);
    EXPECT_NEAR(m.x, 0, eps);
    EXPECT_NEAR(m.y, geometry.pitch_axis_height - geometry.muzzle_below, eps);
    EXPECT_NEAR(m.z, -geometry.muzzle_forward, eps);
}

TEST(World, MuzzleYaw) {
    // yaw+ turns right: +X
    const world::Vec3 m = world::muzzle(geometry, 90, 0, 0.5);
    EXPECT_NEAR(m.x, geometry.muzzle_forward, eps);
    EXPECT_NEAR(m.y, 0.5 + geometry.pitch_axis_height - geometry.muzzle_below, eps);
    EXPECT_NEAR(m.z, 0, eps);
}

TEST(World, MuzzlePitch) {
    // pitching up swings the muzzle up and pulls it back towards the axis
    const world::Vec3 m = world::muzzle(geometry, 0, 90, 0);
    EXPECT_NEAR(m.y, geometry.pitch_axis_height + geometry.muzzle_forward, eps);
    EXPECT_NEAR(m.z, -geometry.muzzle_below, eps);
}

TEST(World, GravityDrop) {
    const world::Shot shot = world::fire(geometry, 0, 0, 0);
    const double t = 0.1;
    const world::Vec3 p = world::position(shot, t);
    EXPECT_NEAR(p.z, shot.origin.z - world::bead_speed * t, eps);
    EXPECT_NEAR(p.y, shot.origin.y - world::gravity * t * t / 2, eps);
}

TEST(World, HitAhead) {
    // the ball's top is above the muzzle at 1 m, a level shot runs into it
    const auto targets = one_target({0, 0, -1});
    const world::Impact impact = world::trace(world::fire(geometry, 0, 0, 0.0), targets);
    ASSERT_EQ(impact.kind, world::Impact::Kind::Target);
    EXPECT_EQ(impact.target, 0u);
    EXPECT_LT(impact.point.z, -0.8);
}

TEST(World, MissFloor) {
    const auto targets = one_target({0, 0, -1});
    const world::Impact impact = world::trace(world::fire(geometry, 90, -20, 0.5), targets);
    ASSERT_EQ(impact.kind, world::Impact::Kind::Floor);
    EXPECT_NEAR(impact.point.y, 0, eps);
    EXPECT_GT(impact.point.x, 0);
}

TEST(World, ShotFromPit) {
    // the muzzle is below the floor; going up through it is not a miss
    const auto targets = one_target({0, 0, -2});
    const world::AimSolution aim = world::required_aim(targets[0].position, -0.5, geometry, limits);
    const world::Impact impact = world::trace(world::fire(geometry, aim.yaw_deg, aim.pitch_deg, -0.5), targets);
    EXPECT_EQ(impact.kind, world::Impact::Kind::Target);
}

TEST(World, RequiredAimHits) {
    for (const world::Vec3 floor_point : {world::Vec3{1, 0, -2}, world::Vec3{-2.5, 0, 1}, world::Vec3{0, 0, 3}}) {
        for (const double mount : {-0.8, 0.0, 0.6}) {
            const auto targets = one_target(floor_point);
            const world::Vec3 centre = targets[0].position;
            const world::AimSolution aim = world::required_aim(centre, mount, geometry, limits);
            ASSERT_EQ(aim.reach, world::Reach::Centre) << floor_point.x << " " << floor_point.z << " mount " << mount;

            // gravity makes it higher than the straight line
            const world::Vec3 axis = world::pitch_axis(geometry, mount);
            const double line = std::atan2(centre.y - axis.y, world::horizontal_distance(centre)) * 180 / std::numbers::pi;
            EXPECT_GT(aim.pitch_deg, line - 2);

            const world::Impact impact = world::trace(world::fire(geometry, aim.yaw_deg, aim.pitch_deg, mount), targets);
            ASSERT_EQ(impact.kind, world::Impact::Kind::Target);
            // the shot reaches the ball's centre line, hitting near the middle of the visible side
            EXPECT_LT(world::length(impact.point - centre), targets[0].radius + 1e-6);
        }
    }
}

TEST(World, Bearing) {
    EXPECT_NEAR(world::required_aim({1, 0.1, 0}, 0, geometry, limits).yaw_deg, 90, 1e-9);
    EXPECT_NEAR(world::required_aim({0, 0.1, 1}, 0, geometry, limits).yaw_deg, 180, 1e-9);
    EXPECT_NEAR(world::required_aim({-1, 0.1, -1}, 0, geometry, limits).yaw_deg, -45, 1e-9);
}

namespace {

// the farthest, a middle and the nearest target
world::Targets spread(const world::Zone& zone) {
    world::Targets targets(zone);
    targets.add({0, 0, -zone.max_distance});
    targets.add({1, 0, -1});
    targets.add({0, 0, -zone.min_distance});
    return targets;
}

}

TEST(World, TurretTooHigh) {
    const world::Zone zone;
    const double mount = world::max_mount(limits, zone, geometry);
    const world::Targets targets = spread(zone);
    for (const world::Target& target : targets.all()) {
        EXPECT_EQ(world::required_aim(target.position, mount, geometry, limits, target.radius).reach, world::Reach::None);
    }
    // lower, the farthest one is clipped at pitch_min first, then hit in the centre
    const world::Target& farthest = targets.all()[0];
    EXPECT_EQ(world::required_aim(farthest.position, mount - 0.1, geometry, limits, farthest.radius).reach, world::Reach::Edge);
    EXPECT_EQ(world::required_aim(farthest.position, mount - 0.2, geometry, limits, farthest.radius).reach, world::Reach::Centre);
}

TEST(World, TargetTooHigh) {
    const world::Zone zone;
    const double lift = world::max_lift(limits, zone, geometry);
    world::Targets targets = spread(zone);
    for (std::size_t i = 0; i < targets.all().size(); ++i) {
        targets.lift(i, lift);
        const world::Target& target = targets.all()[i];
        EXPECT_EQ(world::required_aim(target.position, 0, geometry, limits, target.radius).reach, world::Reach::None);
    }
    // lower, the farthest one is clipped at pitch_max first, then hit in the centre
    const world::Target& farthest = targets.all()[0];
    targets.lift(0, lift - 0.1);
    EXPECT_EQ(world::required_aim(farthest.position, 0, geometry, limits, farthest.radius).reach, world::Reach::Edge);
    targets.lift(0, lift - 0.2);
    EXPECT_EQ(world::required_aim(farthest.position, 0, geometry, limits, farthest.radius).reach, world::Reach::Centre);
}

TEST(World, ReachShape) {
    // about d·tan 25° for the platform and d·tan 30° for the target at 3 m
    const double mount = world::max_mount(limits, {}, geometry);
    EXPECT_GT(mount, 1.0);
    EXPECT_LT(mount, 2.0);
    const double lift = world::max_lift(limits, {}, geometry);
    EXPECT_GT(lift, 1.5);
    EXPECT_LT(lift, 2.5);
}

TEST(World, LiftClamp) {
    world::Targets targets({}, 0.1, 1.5);
    targets.add({0, 0, -2}, 0.5);
    EXPECT_NEAR(targets.all()[0].lift, 0.5, eps);
    EXPECT_NEAR(targets.all()[0].position.y, 0.6, eps);
    targets.lift(0, 3);
    EXPECT_NEAR(targets.all()[0].lift, 1.5, eps);
    targets.lift(0, -1);
    EXPECT_NEAR(targets.all()[0].lift, 0, eps);
    EXPECT_NEAR(targets.all()[0].position.y, 0.1, eps);
    EXPECT_NEAR(targets.all()[0].position.z, -2, eps);
}

TEST(World, MoveKeepsLift) {
    world::Targets targets;
    targets.add({0, 0, -2}, 0.7);
    targets.move(0, {1, 0, 1});
    EXPECT_NEAR(targets.all()[0].lift, 0.7, eps);
    EXPECT_NEAR(targets.all()[0].position.y, 0.8, eps);
    EXPECT_NEAR(targets.all()[0].position.x, 1, eps);
}

TEST(World, LiftedHit) {
    // a target in the air: the solver accounts for the height, the shot hits it
    world::Targets targets;
    targets.add({1, 0, -2}, 1.0);
    const world::Vec3 centre = targets.all()[0].position;
    const world::AimSolution aim = world::required_aim(centre, 0, geometry, limits);
    ASSERT_EQ(aim.reach, world::Reach::Centre);
    const world::Impact impact = world::trace(world::fire(geometry, aim.yaw_deg, aim.pitch_deg, 0), targets.all());
    EXPECT_EQ(impact.kind, world::Impact::Kind::Target);
}

TEST(World, EdgeShot) {
    // raise the turret until the centre of a ball on the floor needs less than pitch_min:
    // right after that the ball is only clipped, and a shot at pitch_min does hit it
    world::Targets targets;
    targets.add({0, 0, -2});
    const world::Target& target = targets.all()[0];
    double mount = 0;
    while (world::required_aim(target.position, mount, geometry, limits, target.radius).reach == world::Reach::Centre) {
        mount += 0.01;
    }
    const world::AimSolution aim = world::required_aim(target.position, mount, geometry, limits, target.radius);
    EXPECT_EQ(aim.reach, world::Reach::Edge);
    EXPECT_LT(aim.pitch_deg, limits.pitch_min_deg);
    const world::Impact impact = world::trace(world::fire(geometry, aim.yaw_deg, limits.pitch_min_deg, mount), targets.all());
    EXPECT_EQ(impact.kind, world::Impact::Kind::Target);
}

TEST(World, ZoneClamp) {
    const world::Zone zone;
    world::Targets targets(zone);
    targets.add({0.1, 0, 0.1});
    targets.add({10, 0, 0});
    targets.add({0, 0, 0});
    EXPECT_NEAR(world::horizontal_distance(targets.all()[0].position), zone.min_distance, eps);
    EXPECT_NEAR(world::horizontal_distance(targets.all()[1].position), zone.max_distance, eps);
    EXPECT_NEAR(targets.all()[2].position.z, -zone.min_distance, eps);
    // bearing kept, ball on the floor
    EXPECT_NEAR(targets.all()[0].position.x, targets.all()[0].position.z, eps);
    EXPECT_NEAR(targets.all()[0].position.y, targets.radius(), eps);

    targets.move(1, {0, 0, 0.2});
    EXPECT_NEAR(targets.all()[1].position.z, zone.min_distance, eps);
}

TEST(World, MaxTargets) {
    world::Targets targets;
    for (std::size_t i = 0; i < world::Targets::max_count; ++i) {
        EXPECT_TRUE(targets.add({1, 0, -1}));
    }
    EXPECT_FALSE(targets.add({1, 0, -1}));
    targets.remove(0);
    EXPECT_TRUE(targets.add({1, 0, -1}));
    EXPECT_THROW(targets.remove(10), std::out_of_range);
}
