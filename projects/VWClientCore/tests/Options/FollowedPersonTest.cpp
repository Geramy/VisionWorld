#include <VWClientCore/Options/FollowedPerson.hpp>

#include <gtest/gtest.h>

#include <numbers>
#include <vector>

namespace vw::client {
namespace {

constexpr PlayerId kAda{7};
constexpr HeadPose kHead{.y = 1.6F};
constexpr float kFrame = 1.0F / 90.0F;

std::vector<AvatarPose> ada_at(float x, float z) {
    return {{.player = PlayerId{3}, .offset = {0, 0, -2}}, {.player = kAda, .offset = {x, 0, z}}};
}

FollowedPerson straight_ahead() {
    return {kAda, {{0.0F, kHead.y, 0.0F}, {0.0F, 0.0F, -1.0F}}, 5.0F};
}

TEST(FollowedPersonTest, GoesGentlyWhereTheyWalk) {
    auto person = straight_ahead();
    ASSERT_TRUE(person.update(ada_at(3, -4), {}, kHead, kFrame));
    EXPECT_GT(person.look().direction.x(), 0.0F);
    EXPECT_LT(person.look().direction.x(), 0.1F) << "no jump";
    for (int i = 0; i < 90; ++i) {
        ASSERT_TRUE(person.update(ada_at(3, -4), {}, kHead, kFrame));
    }
    EXPECT_NEAR(person.look().direction.x() / -person.look().direction.z(), 0.75F, 0.02F);
    EXPECT_NEAR(person.metres_away(), 5.0F, 0.1F);
    EXPECT_LT(person.look().direction.y(), 0.0F) << "their chest is lower than the eyes";
}

TEST(FollowedPersonTest, KnowsThatTheRoomTurned) {
    RoomPlacement room;
    room.turn_about({}, std::numbers::pi_v<float> / 2);
    auto person = straight_ahead();
    EXPECT_TRUE(person.update(ada_at(-5, 0), room, kHead, 10.0F));
    EXPECT_NEAR(person.look().direction.x(), 0.0F, 0.01F);
    EXPECT_FALSE(person.update(ada_at(0, -5), room, kHead, kFrame)) << "now beside the player";
}

TEST(FollowedPersonTest, EndsWhenTheyLeave) {
    auto person = straight_ahead();
    EXPECT_FALSE(person.update({}, {}, kHead, kFrame)) << "the world";
    EXPECT_FALSE(person.update(ada_at(0, 5), {}, kHead, kFrame)) << "the view";
}

}  // namespace
}  // namespace vw::client
