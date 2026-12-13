#include <VWClientCore/Options/FollowedPlace.hpp>

#include "../World/Cities.hpp"

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr HeadPose kHead{.y = 1.6F};
const wire::WorldPosition kOrigin = kCities.place(3, -2, {0, 0, 0});

wire::WorldPosition at(float x, float z) {
    return moved_by(kOrigin, {x, 0, z});
}

/// Looks at the ground 4 m ahead.
FollowedPlace ahead() {
    return {at(0, -4), at(0, 0), {{0.0F, kHead.y, 0.0F}, {0.0F, -0.37F, -0.93F}}};
}

TEST(FollowedPlaceTest, StaysInTheWorldWhileThePlayerWalks) {
    auto place = ahead();
    RoomPlacement room;
    ASSERT_TRUE(place.update(room, kHead, at(0, 0), Scene{kOrigin}));
    EXPECT_NEAR(place.look().direction.y() / place.look().direction.z(), 0.4F, 0.001F);

    room.move_by(0.0F, -8.0F);
    ASSERT_TRUE(place.update(room, kHead, at(0, -8), Scene{kOrigin}));
    EXPECT_GT(place.look().direction.z(), 0.9F) << "they walked past it";
}

TEST(FollowedPlaceTest, EndsWhenTheyHaveWalkedAway) {
    auto place = ahead();
    EXPECT_TRUE(place.update({}, kHead, at(19, 0), Scene{kOrigin}));
    EXPECT_FALSE(place.update({}, kHead, at(15, 15), Scene{kOrigin}));
}

}  // namespace
}  // namespace vw::client
