#include <VWClientCore/Things/ThingGrip.hpp>

#include <VWShared/Things/Footprint.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::client {
namespace {

using avatar::Vector3;
using things::Thing;
using things::ThingPlace;

Thing box_at(float x, float y, float z) {
    return {.id = ThingId{1}, .pose = {.place = ThingPlace::at({x, y, z})}};
}

TEST(ThingGripTest, WhatIsNearGoesWithTheHandAndWhatIsFarGoesFurther) {
    const auto box = box_at(100, 5, 100);
    const auto near = ThingGrip{GripWay::Move, box, {0, 0, -0.5F}}.moved({0.1F, 0.2F, -0.3F});
    EXPECT_EQ(near.pose.place, ThingPlace::at({100.1F, 5.2F, 99.7F}));
    const auto far = ThingGrip{GripWay::Move, box, {0, 0, -6.0F}}.moved({0.1F, 0, 0});
    EXPECT_NEAR(far.pose.place.metres().x, 101.0F, 0.001F);
    const auto back = ThingGrip{GripWay::Move, box, {0, 0, -6.0F}}.moved({});
    EXPECT_EQ(back, box);
}

TEST(ThingGripTest, NothingLeavesItsCity) {
    const ThingGrip grip{GripWay::Move, box_at(1, 5, 1'000), {0, 0, -100}};
    const auto moved = grip.moved({-3, 0, 3});
    EXPECT_TRUE(things::Footprint::of(moved.form, moved.pose).is_inside_city());
    EXPECT_EQ(moved.pose.place.metres(), (Vector3{0.5F, 5, 1'023.5F}));
}

TEST(ThingGripTest, AHandToTheRightTurnsTheNearSideToTheRight) {
    const ThingGrip grip{GripWay::Turn, box_at(100, 5, 100), {0, 0, -3}};
    const auto turned = grip.moved({ThingGrip::kMetresForATurn / 4, 0, 0});
    const auto near = turned.pose.turn.rotation().turn({0, 0, 1});
    EXPECT_NEAR(near.x, 1.0F, 0.001F);
    EXPECT_EQ(turned.pose.place, box_at(100, 5, 100).pose.place);
}

TEST(ThingGripTest, GrowsWhereItStands) {
    const ThingGrip grip{GripWay::Size, box_at(100, 5, 100), {0, 0, -3}};
    const auto larger = grip.moved({0, ThingGrip::kMetresForDouble, 0});
    EXPECT_EQ(larger.form.size, things::ThingSize::cube(2'000));
    EXPECT_NEAR(larger.pose.place.metres().y, 5.5F, 0.001F);
    EXPECT_EQ(grip.moved({0, 9, 0}).form.size, things::ThingSize::cube(64'000));
    EXPECT_EQ(grip.moved({0, -9, 0}).form.size, things::ThingSize::cube(10));
}

TEST(ThingGripTest, KeepsTheProportions) {
    auto plank = box_at(100, 5, 100);
    plank.form.size = {4'000, 20, 200};
    const ThingGrip grip{GripWay::Size, plank, {0, 0, -3}};
    EXPECT_EQ(grip.moved({0, -9, 0}).form.size, (things::ThingSize{2'000, 10, 100}));
}

}  // namespace
}  // namespace vw::client
