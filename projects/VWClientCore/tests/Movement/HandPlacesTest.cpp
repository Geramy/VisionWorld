#include <VWClientCore/Movement/HandPlaces.hpp>
#include <VWClientCore/Movement/PinchTracker.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

const wire::Vec3 kLeft{-0.2F, 1.0F, -0.4F};
const wire::Vec3 kRight{0.2F, 1.0F, -0.4F};

TEST(HandPlacesTest, APinchBelongsToTheNearerHand) {
    const HandPlaces both{.left = kLeft, .right = kRight};
    EXPECT_EQ(both.hand_at(-0.15F, 1.05F, -0.45F), Hand::Left);
    EXPECT_EQ(both.hand_at(0.15F, 1.05F, -0.45F), Hand::Right);
}

TEST(HandPlacesTest, ItStaysUnknownWhenBothHandsCouldBeItOrNeither) {
    const HandPlaces both{.left = kLeft, .right = kRight};
    EXPECT_EQ(both.hand_at(0.0F, 1.0F, -0.4F), Hand::Unknown);
    EXPECT_EQ(both.hand_at(0.0F, 2.0F, -0.4F), Hand::Unknown);
    EXPECT_EQ(HandPlaces{}.hand_at(0.0F, 0.0F, 0.0F), Hand::Unknown);
}

TEST(HandPlacesTest, OneHandInSightIsNotTakenForTheOther) {
    const HandPlaces left{.left = kLeft};
    EXPECT_EQ(left.hand_at(-0.15F, 1.05F, -0.45F), Hand::Left);
    EXPECT_EQ(left.hand_at(0.25F, 1.0F, -0.4F), Hand::Unknown);
    EXPECT_EQ(left.hand_at(-0.05F, 1.0F, -0.4F), Hand::Unknown) << "the other may be there";
}

TEST(HandPlacesTest, ARightHandNeverWalksThoughTheSystemNamesNone) {
    const HandPlaces both{.left = kLeft, .right = kRight};
    PinchTracker tracker{WalkingWith::Left};
    const auto pinch_at = [&](std::int64_t id, float x) {
        return tracker.update(
            {.id = id, .hand = both.hand_at(x, 1.0F, -0.4F), .is_held = true, .x = x, .y = 1, .z = -0.4F});
    };
    const auto right = pinch_at(1, 0.2F).moving();
    EXPECT_FALSE(right.walking || right.other);
    const auto unsure = pinch_at(1, 0.0F).moving();
    EXPECT_FALSE(unsure.walking || unsure.other) << "it stays the right one";
    EXPECT_TRUE(pinch_at(2, -0.2F).moving().walking);
}

}  // namespace
}  // namespace vw::client
