#include "TestWorld.hpp"

#include <gtest/gtest.h>

#include <random>

namespace vw::physics::test {
namespace {

/// How many of 100 things fly through a wall that stands firm. They hit it at all angles and
/// at all moments of a step.
[[nodiscard]] int through_wall(const BodyKind& thing, float thickness, float metres_per_second,
                               float most_spin = 0.0F) {
    const Field field;
    std::mt19937 random{7};
    const auto any = [&random](float from, float to) {
        return from + (to - from) * static_cast<float>(random() % 4096) / 4096.0F;
    };
    int through = 0;
    for (int i = 0; i < 100; ++i) {
        auto world = world_with(Waves{0.0}, Settings{}, 1);
        const double wall_east = 6.0F + any(0.0F, metres_per_second / kASecond);
        const BodyKind wall{.shape = kUnitBox,
                            .material = kWood,
                            .motion = Motion::Fixed,
                            .scale = {thickness, 4.0F, 12.0F}};
        EXPECT_EQ(world.put({.card = {BodyId{1}, {}}, .made = wall,
                             .place = field.beside(wall_east, 0.0, 2.0), .turn = field.turn()}),
                  Refusal::None);
        const auto speed = field.east * metres_per_second +
                           field.north * (metres_per_second * any(-0.15F, 0.15F));
        EXPECT_EQ(world.put({.card = {BodyId{2}, {}}, .made = thing,
                             .place = field.beside(0.0, any(0.0F, 0.3F), 1.5),
                             .turn = field.turn(), .speed = Real3::from(speed),
                             .spin = {any(0.0F, most_spin), any(0.0F, most_spin),
                                      any(0.0F, most_spin)}}),
                  Refusal::None);
        for (int step = 0; step < kASecond; ++step) {
            world.step();
        }
        const auto place = world.look_at(BodyId{2})->place;
        const auto behind = (place - field.beside(wall_east, 0.0, 0.0)).dot(field.east);
        through += behind > 0.3 && place.height() < 3.9 ? 1 : 0;
    }
    return through;
}

TEST(WallTest, ThrownThingsDoNotGoThroughThinWalls) {
    const BodyKind ball{.shape = kUnitBall, .material = kRubber, .scale = {0.22F, 0.22F, 0.22F}};
    const BodyKind pebble{.shape = kUnitBall, .material = kWood, .scale = {0.04F, 0.04F, 0.04F}};
    for (const float speed : {10.0F, 40.0F, 160.0F}) {
        EXPECT_EQ(through_wall(ball, 0.05F, speed), 0) << speed;
        EXPECT_EQ(through_wall(pebble, 0.02F, speed), 0) << speed;
    }
}

TEST(WallTest, ACarAtFullSpeedDoesNotGoThroughAWall) {
    const BodyKind car{.shape = kUnitBox,
                       .material = kWood,
                       .scale = {4.5F, 1.4F, 1.8F},
                       .kilograms = 1500.0F};
    for (const float speed : {20.0F, 60.0F, 100.0F}) {
        EXPECT_EQ(through_wall(car, 0.2F, speed), 0) << speed;
    }
}

TEST(WallTest, WhatIsLongAndTumblesDoesNotSlipThrough) {
    const BodyKind stick{.shape = kUnitBox, .material = kWood, .scale = {0.04F, 1.0F, 0.04F}};
    const BodyKind plank{.shape = kUnitBox, .material = kWood, .scale = {0.03F, 2.0F, 0.2F}};
    for (const float speed : {10.0F, 20.0F, 40.0F}) {
        EXPECT_EQ(through_wall(stick, 0.05F, speed, 20.0F), 0) << speed;
        EXPECT_EQ(through_wall(plank, 0.05F, speed, 20.0F), 0) << speed;
    }
}

}  // namespace
}  // namespace vw::physics::test
