#include <VWClientCore/Movement/PinchTracker.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(PinchTrackerTest, GivesEachHandItsJob) {
    PinchTracker tracker{WalkingWith::Left};
    tracker.update({.id = 1, .hand = Hand::Right, .is_held = true, .x = 1});
    const auto held = tracker.update({.id = 2, .hand = Hand::Left, .is_held = true, .x = 2});
    ASSERT_TRUE(held.walking && held.other);
    EXPECT_FLOAT_EQ(held.walking->x, 2.0F);
    EXPECT_FLOAT_EQ(held.other->x, 1.0F);

    const auto after = tracker.update({.id = 2, .hand = Hand::Left});
    EXPECT_FALSE(after.walking);
    EXPECT_TRUE(after.other);
}

TEST(PinchTrackerTest, FollowsAPinchAndTellsItFromTheNext) {
    PinchTracker tracker{WalkingWith::Left};
    const auto first = tracker.update({.id = 1, .hand = Hand::Left, .is_held = true, .x = 1});
    const auto moved = tracker.update({.id = 1, .hand = Hand::Left, .is_held = true, .x = 2});
    const auto next = tracker.update({.id = 5, .hand = Hand::Left, .is_held = true, .x = 3});
    ASSERT_TRUE(first.walking && moved.walking && next.walking);
    EXPECT_EQ(first.walking->number, moved.walking->number);
    EXPECT_FLOAT_EQ(moved.walking->x, 2.0F);
    EXPECT_NE(next.walking->number, moved.walking->number);

    // The end of the old pinch says nothing about the new one.
    EXPECT_TRUE(tracker.update({.id = 1, .hand = Hand::Left}).walking);
}

TEST(PinchTrackerTest, RemembersWhereThePlayerLookedAtFirst) {
    PinchTracker tracker{WalkingWith::Left};
    const Ray first{{0, 1.5F, 0}, {0, 0, -1}};
    const Ray later{{0, 1.5F, 0}, {1, 0, 0}};
    tracker.update({.id = 1, .hand = Hand::Right, .is_held = true, .ray = first});
    const auto held = tracker.update({.id = 1, .hand = Hand::Right, .is_held = true, .ray = later});
    ASSERT_TRUE(held.other && held.other->ray);
    EXPECT_FLOAT_EQ(held.other->ray->direction.z(), -1.0F);
    ASSERT_TRUE(held.other->ray_now);
    EXPECT_FLOAT_EQ(held.other->ray_now->direction.x(), 1.0F);

    const auto next = tracker.update({.id = 2, .hand = Hand::Right, .is_held = true});
    ASSERT_TRUE(next.other);
    EXPECT_FALSE(next.other->ray);
}

TEST(PinchTrackerTest, ChangesTheWalkingHandOnlyForNewPinches) {
    PinchTracker tracker{WalkingWith::Left};
    const auto before = tracker.update({.id = 1, .hand = Hand::Left, .is_held = true});
    tracker.walk_with(WalkingWith::Right);
    const auto held = tracker.update({.id = 1, .hand = Hand::Left, .is_held = true});
    ASSERT_TRUE(held.walking);
    EXPECT_EQ(held.walking->use, PinchUse::Moves);
    tracker.update({.id = 1, .hand = Hand::Left});

    const auto left = tracker.update({.id = 2, .hand = Hand::Left, .is_held = true});
    EXPECT_FALSE(left.walking);
    const auto both = tracker.update({.id = 3, .hand = Hand::Right, .is_held = true});
    ASSERT_TRUE(before.walking && both.walking && both.other);
    EXPECT_NE(both.other->number, before.walking->number);
    EXPECT_NE(both.walking->number, before.walking->number);
}

TEST(PinchTrackerTest, AHandThatFallsSilentHasLetGo) {
    PinchTracker tracker{WalkingWith::Left};
    tracker.update({.id = 1, .hand = Hand::Left, .is_held = true, .seconds = 10});
    EXPECT_TRUE(
        tracker.update({.id = 2, .hand = Hand::Right, .is_held = true, .seconds = 10.1}).walking);
    EXPECT_FALSE(
        tracker.update({.id = 2, .hand = Hand::Right, .is_held = true, .seconds = 10.5}).walking);
}

}  // namespace
}  // namespace vw::client
