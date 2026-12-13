#include <VWVoice/People/HeardPlaces.hpp>

#include <gtest/gtest.h>

#include <numbers>
#include <vector>

namespace vw::voice {
namespace {

constexpr PlayerId kBob{2};
constexpr float kQuarterTurn = std::numbers::pi_v<float> / 2.0F;

class HeardPlacesTest : public testing::Test {
protected:
    HeardPlacesTest() {
        conversation_.set_neighbours(std::vector<net::Neighbour>{
            {.player = kBob, .endpoint = {}, .local_endpoints = {}}});
    }

    /// With the player's eyes at 1.6 m.
    [[nodiscard]] HeardPlaces places(float yaw = 0.0F, float pitch = 0.0F) const {
        return HeardPlaces::of(conversation_, people_, {0, 1.6F, 0, yaw, pitch}, room_);
    }

    Conversation conversation_;
    client::RoomPlacement room_;
    /// Two metres ahead, and they look at the player.
    std::vector<client::AvatarPose> people_{
        {.player = kBob, .offset = {0, 0, -2}, .yaw = 2 * kQuarterTurn}};
};

TEST_F(HeardPlacesTest, VoicesComeFromTheMouth) {
    const auto voice = places().voices[0];
    EXPECT_NEAR(voice.mouth.x(), 0.0F, 0.01F);
    EXPECT_NEAR(voice.mouth.y(), 1.58F, 0.01F);
    EXPECT_NEAR(voice.mouth.z(), -1.9F, 0.01F);
    EXPECT_GT(voice.gain, 0.5F);
    EXPECT_EQ(places().voices[1].gain, 0.0F) << "an empty seat";
}

TEST_F(HeardPlacesTest, TurningTheRoomMovesThemAround) {
    // The player turns left with the stick, so what was ahead is now at the right.
    room_.turn_about({}, kQuarterTurn);
    const auto voice = places().voices[0];
    EXPECT_NEAR(voice.mouth.x(), 1.9F, 0.01F);
    EXPECT_NEAR(voice.mouth.z(), 0.0F, 0.01F);
}

TEST_F(HeardPlacesTest, HeadsTurnAndNod) {
    const auto left = places(kQuarterTurn);
    EXPECT_NEAR(left.ahead.x(), -1.0F, 1e-5F);
    EXPECT_NEAR(left.up.y(), 1.0F, 1e-5F);
    const auto up = places(0.0F, kQuarterTurn);
    EXPECT_NEAR(up.ahead.y(), 1.0F, 1e-5F);
    EXPECT_NEAR(up.up.z(), 1.0F, 1e-5F);
}

TEST_F(HeardPlacesTest, NobodyIsHeardWhoIsBlockedOrNotThere) {
    people_[0].is_blocked = true;
    EXPECT_EQ(places().voices[0].gain, 0.0F);
    people_.clear();
    EXPECT_EQ(places().voices[0].gain, 0.0F);
}

}  // namespace
}  // namespace vw::voice
