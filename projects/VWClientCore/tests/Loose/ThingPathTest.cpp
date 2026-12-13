#include <VWClientCore/Loose/ThingPath.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::client {
namespace {

using physics::Real3;
using physics::Turn;
using Moment = ThingPath::Moment;

const globe::Place kStart = globe::Place::above(globe::Vector{0.0, 1.0, 0.0}, 10.0);

[[nodiscard]] Moment flying_at(double at) {
    constexpr double kGravity = 9.8;
    const auto seconds = static_cast<float>(at);
    Moment moment;
    moment.at = at;
    moment.place = globe::Place::at(
        kStart.from_centre() + globe::Vector{4.0 * at, 6.0 * at - 0.5 * kGravity * at * at, 0.0});
    // Four times around in a second, about a level axis.
    moment.spin = {0.0F, 0.0F, 25.0F};
    moment.turn = {0.0F, 0.0F, std::sin(12.5F * seconds), std::cos(12.5F * seconds)};
    moment.speed = {4.0F, 6.0F - 9.8F * seconds, 0.0F};
    return moment;
}

[[nodiscard]] Moment resting_at(double at, double east) {
    Moment moment;
    moment.at = at;
    moment.place = globe::Place::at(kStart.from_centre() + globe::Vector{east, 0.0, 0.0});
    moment.is_at_rest = true;
    return moment;
}

[[nodiscard]] float apart(const Turn& a, const Turn& b) {
    const auto change = a * b.back();
    return 2.0F * Real3{change.x, change.y, change.z}.length();
}

TEST(ThingPathTest, BetweenTwoMomentsItFliesAlongItsCurve) {
    ThingPath path;
    path.add(flying_at(0.0));
    path.add(flying_at(1.0 / 3.0));
    for (double at = 0.0; at < 0.333; at += 0.011) {
        const auto shown = path.moment_at(at);
        const auto real = flying_at(at);
        EXPECT_LT((shown.place - real.place).length(), 0.001) << at;
        EXPECT_LT((shown.speed - real.speed).length(), 0.01F) << at;
        EXPECT_LT(apart(shown.turn, real.turn), 0.01F) << at;
    }
}

TEST(ThingPathTest, WhatLayStillMovesOnlyWhenItWasPushed) {
    ThingPath path;
    path.add(resting_at(1.0, 0.0));
    auto pushed = resting_at(9.0, 0.05);
    pushed.is_at_rest = false;
    pushed.speed = {1.5F, 0.0F, 0.0F};
    path.add(pushed);
    EXPECT_EQ(path.moment_at(8.9).place, resting_at(0.0, 0.0).place);
    EXPECT_NEAR(path.newest_gap(), 1.0 / 30.0, 1.0e-9);
    EXPECT_EQ(path.moment_at(9.0).place, pushed.place);
}

TEST(ThingPathTest, WithoutNewsItGoesOnForAMomentOnly) {
    ThingPath path;
    path.add(flying_at(0.0));
    EXPECT_NEAR((path.moment_at(0.1).place - kStart).x, 0.4, 0.001);
    EXPECT_EQ(path.moment_at(1.0).place, path.moment_at(5.0).place);
}

TEST(ThingPathTest, LateAndDoubleNewsIsPutInOrder) {
    ThingPath path;
    EXPECT_TRUE(path.add(flying_at(0.0)));
    EXPECT_TRUE(path.add(flying_at(0.4)));
    EXPECT_TRUE(path.add(flying_at(0.2)));
    EXPECT_FALSE(path.add(flying_at(0.2)));
    EXPECT_DOUBLE_EQ(path.newest().at, 0.4);
    EXPECT_DOUBLE_EQ(path.newest_gap(), 0.2);
    path.forget_before(0.45);
    EXPECT_DOUBLE_EQ(path.moment_at(0.0).at, 0.2);
}

TEST(ThingPathTest, ThatItRestsCountsMoreThanAWordOfTheSameMoment) {
    ThingPath path;
    path.add(flying_at(0.2));
    EXPECT_TRUE(path.add(resting_at(0.2, 3.0)));
    EXPECT_TRUE(path.newest().is_at_rest);
    EXPECT_FALSE(path.add(flying_at(0.2)));
    EXPECT_EQ(path.moment_at(7.0).place, resting_at(0.0, 3.0).place);
}

}  // namespace
}  // namespace vw::client
