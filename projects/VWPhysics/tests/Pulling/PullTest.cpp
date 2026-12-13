#include "../World/TestWorld.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace vw::physics::test {
namespace {

constexpr BodyId kThing{1};
constexpr float kStep = Settings{}.step_seconds;

class PullTest : public testing::Test {
protected:
    /// A box of wood with sides of `metres`. 0.2 m weigh 5 kg, 0.3 m 16 kg and 1 m 600 kg.
    void put_box(float metres, double height) {
        BodyKind kind{.shape = kUnitBox, .material = kWood};
        kind.scale = {metres, metres, metres};
        ASSERT_EQ(world_.put({.card = {kThing, kBox},
                              .made = kind,
                              .place = field_.beside(0.0, 0.0, height),
                              .turn = field_.turn()}),
                  Refusal::None);
    }
    void hold_at(double east, double north, double height, int steps) {
        for (int i = 0; i < steps; ++i) {
            world_.pull(kThing, {.place = field_.beside(east, north, height),
                                 .turn = field_.turn()});
            world_.step();
        }
    }
    [[nodiscard]] BodyView thing() const { return *world_.look_at(kThing); }
    [[nodiscard]] double away_from(double east, double north, double height) const {
        return (thing().place - field_.beside(east, north, height)).length();
    }

    Field field_;
    Waves level_{0.0};
    decltype(world_with(level_, Settings{}, 1)) world_{world_with(level_, Settings{}, 1)};
};

TEST_F(PullTest, AHeldThingHangsWhereTheHandIs) {
    put_box(0.3F, 1.0);
    hold_at(0.2, 0.1, 1.3, 2 * kASecond);
    EXPECT_LT(away_from(0.2, 0.1, 1.3), 0.001);
    EXPECT_LT(thing().speed.length(), 0.001F);
    EXPECT_LT(thing().spin.length(), 0.001F);
}

TEST_F(PullTest, WhoeverLetsGoThrows) {
    put_box(0.2F, 1.0);
    const auto east = Real3::from(field_.east);
    const auto up = Real3::from(field_.up);
    const auto throwing = east * 3.0F + up * 2.0F;
    for (int i = 1; i <= kASecond / 2; ++i) {
        const auto seconds = static_cast<double>(kStep) * i;
        world_.pull(kThing, {.place = field_.beside(3.0 * seconds, 0.0, 1.0 + 2.0 * seconds),
                             .turn = field_.turn(),
                             .speed = throwing});
        world_.step();
    }
    EXPECT_LT(away_from(1.5, 0.0, 2.0), 0.01);
    EXPECT_NEAR(thing().speed.dot(east), 3.0F, 0.02F);
    EXPECT_NEAR(thing().speed.dot(up), 2.0F, 0.02F);
    // It flies on by itself.
    for (int i = 0; i < kASecond / 2; ++i) {
        world_.step();
    }
    EXPECT_NEAR((thing().place - field_.beside(0.0, 0.0, 0.0)).dot(field_.east), 3.0, 0.03);
}

TEST_F(PullTest, WhatIsTooHeavyStaysOnTheGround) {
    put_box(1.0F, 0.5);
    hold_at(0.0, 0.0, 1.5, 3 * kASecond);
    EXPECT_LT(away_from(0.0, 0.0, 0.5), 0.01);
}

TEST_F(PullTest, AWallHoldsItBackWithoutShaking) {
    put_box(0.3F, 1.0);
    BodyKind wall{.shape = kUnitBox, .material = kWood, .motion = Motion::Fixed};
    wall.scale = {0.2F, 4.0F, 4.0F};
    ASSERT_EQ(world_.put({.card = {BodyId{2}, kBox},
                          .made = wall,
                          .place = field_.beside(1.0, 0.0, 1.5),
                          .turn = field_.turn()}),
              Refusal::None);
    hold_at(1.4, 0.0, 1.0, 3 * kASecond);
    auto nearest = 10.0;
    auto furthest = -10.0;
    auto fastest = 0.0F;
    for (int i = 0; i < 2 * kASecond; ++i) {
        hold_at(1.4, 0.0, 1.0, 1);
        const auto east = (thing().place - field_.beside(0.0, 0.0, 1.0)).dot(field_.east);
        nearest = std::min(nearest, east);
        furthest = std::max(furthest, east);
        fastest = std::max({fastest, thing().speed.length(), thing().spin.length()});
    }
    EXPECT_NEAR(furthest, 0.75, 0.01);
    EXPECT_LT(furthest - nearest, 0.0005);
    EXPECT_LT(fastest, 0.02F);
}

TEST_F(PullTest, ItTurnsWithTheHand) {
    put_box(0.3F, 1.0);
    const auto up = Real3::from(field_.up);
    constexpr float kAlmostAround = 1.4F;
    const auto wanted = Turn{up.x * std::sin(kAlmostAround), up.y * std::sin(kAlmostAround),
                             up.z * std::sin(kAlmostAround), std::cos(kAlmostAround)} *
                        field_.turn();
    for (int i = 0; i < 3 * kASecond; ++i) {
        world_.pull(kThing, {.place = field_.beside(0.0, 0.0, 1.0), .turn = wanted});
        world_.step();
    }
    const auto left = wanted * thing().turn.back();
    EXPECT_GT(std::fabs(left.w), 0.99999F);
    EXPECT_LT(thing().spin.length(), 0.001F);
}

TEST_F(PullTest, NonsenseIsNotFollowed) {
    put_box(0.3F, 1.0);
    world_.pull(kThing, {.place = field_.beside(0.0, 0.0, 1.0),
                         .turn = field_.turn(),
                         .speed = {NAN, 0.0F, 0.0F}});
    world_.pull(kThing, {.place = field_.beside(0.0, 0.0, 1.0), .turn = {0.0F, 0.0F, 0.0F, 0.0F}});
    world_.step();
    EXPECT_TRUE(std::isfinite(thing().speed.length()));
    EXPECT_LT(away_from(0.0, 0.0, 1.0), 0.01);
}

}  // namespace
}  // namespace vw::physics::test
