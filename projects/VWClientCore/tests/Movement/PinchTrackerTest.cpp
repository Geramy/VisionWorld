#include <VWClientCore/Movement/PinchTracker.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(PinchTrackerTest, GivesEachHandItsJob) {
    PinchTracker tracker{Hand::Left};
    tracker.update({.id = 1, .hand = Hand::Right, .is_held = true, .x = 1});
    const auto held = tracker.update({.id = 2, .hand = Hand::Left, .is_held = true, .x = 2});
    ASSERT_TRUE(held.walking && held.turning);
    EXPECT_FLOAT_EQ(held.walking->x, 2.0F);
    EXPECT_FLOAT_EQ(held.turning->x, 1.0F);

    const auto after = tracker.update({.id = 2, .hand = Hand::Left});
    EXPECT_FALSE(after.walking);
    EXPECT_TRUE(after.turning);
}

TEST(PinchTrackerTest, FollowsAPinchAndTellsItFromTheNext) {
    PinchTracker tracker{Hand::Left};
    const auto first = tracker.update({.id = 1, .is_held = true, .x = 1});
    const auto moved = tracker.update({.id = 1, .is_held = true, .x = 2});
    const auto next = tracker.update({.id = 5, .hand = Hand::Left, .is_held = true, .x = 3});
    ASSERT_TRUE(first.walking && moved.walking && next.walking);
    EXPECT_EQ(first.walking->number, moved.walking->number);
    EXPECT_FLOAT_EQ(moved.walking->x, 2.0F);
    EXPECT_NE(next.walking->number, moved.walking->number);

    // The end of the old pinch says nothing about the new one.
    EXPECT_TRUE(tracker.update({.id = 1, .hand = Hand::Left}).walking);
}

TEST(PinchTrackerTest, AHandThatFallsSilentHasLetGo) {
    PinchTracker tracker{Hand::Left};
    tracker.update({.id = 1, .hand = Hand::Left, .is_held = true, .seconds = 10});
    EXPECT_TRUE(
        tracker.update({.id = 2, .hand = Hand::Right, .is_held = true, .seconds = 10.1}).walking);
    EXPECT_FALSE(
        tracker.update({.id = 2, .hand = Hand::Right, .is_held = true, .seconds = 10.5}).walking);
}

}  // namespace
}  // namespace vw::client
