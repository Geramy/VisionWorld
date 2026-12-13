#include <VWClientCore/World/OtherPlayers.hpp>

#include "Cities.hpp"

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Packets/Movement/VWAvatarsPacket.hpp>

#include <gtest/gtest.h>

#include <limits>

namespace vw::client {
namespace {

constexpr PlayerId kSelf{1};
constexpr PlayerId kGrace{2};
constexpr std::uint16_t kTicksPerSecond = 30;
const wire::WorldPosition kPlace = kCities.place(0, 0, {1023, 0, 5});

class OtherPlayersTest : public testing::Test {
protected:
    /// Grace, `metres` east of kPlace and running east at 30 m/s.
    void hear(std::uint32_t tick, float metres) {
        const std::vector<wire::AvatarState> avatars{
            {1, 0, kPlace, {}, 0, 1},
            {2, 0, moved_by(kPlace, {metres, 0, 0}), {30, 0, 0}, 0, 1}};
        others_.heard_of(avatars, kSelf, tick);
    }

    void advance(std::uint32_t tick) { others_.advance_to(tick, kTicksPerSecond); }

    float graces_metres() {
        return offset_between(kPlace, others_.in_view().at(kGrace).position()).x();
    }

    OtherPlayers others_;
};

TEST_F(OtherPlayersTest, ShowsOnlyOthersAndForgetsWhoLeft) {
    others_.joined(kGrace, "Grace");
    advance(5);
    hear(5, 0);
    EXPECT_EQ(others_.in_view().size(), 1U);
    EXPECT_TRUE(others_.in_view().contains(kGrace));
    EXPECT_EQ(others_.name_of(kGrace), "Grace");

    others_.left(kGrace);
    hear(5, 0);
    EXPECT_TRUE(others_.in_view().empty());
    EXPECT_EQ(others_.name_of(kGrace), "");
}

TEST_F(OtherPlayersTest, ThoseLeftOutKeepGoing) {
    const auto start = std::numeric_limits<std::uint32_t>::max() - 1;
    advance(start);
    hear(start, 0);
    advance(start + 4);
    EXPECT_NEAR(graces_metres(), 4.0F, 0.001F);
    EXPECT_EQ(others_.average_age_ticks(), 4.0);

    hear(start + 4, 3.5F);
    EXPECT_NEAR(graces_metres(), 3.5F, 0.001F);
    hear(start + 2, 1.0F);
    EXPECT_NEAR(graces_metres(), 3.5F, 0.001F) << "an older datagram came late";
}

TEST_F(OtherPlayersTest, ALateDatagramIsMovedOnToo) {
    advance(10);
    hear(8, 2.0F);
    EXPECT_NEAR(graces_metres(), 4.0F, 0.001F);
}

TEST_F(OtherPlayersTest, KeepsWhatItTrulyHeardLately) {
    advance(10);
    hear(10, 0);
    advance(12);
    hear(12, 2.0F);
    hear(11, 1.0F);
    ASSERT_EQ(others_.recent().size(), 3U);
    EXPECT_EQ(others_.recent().back().tick, 11U);
    EXPECT_FLOAT_EQ(offset_between(kPlace, others_.recent().back().avatar.position()).x(), 1.0F);

    advance(19);
    EXPECT_EQ(others_.recent().size(), 2U);
    others_.left(kGrace);
    EXPECT_TRUE(others_.recent().empty());
}

TEST_F(OtherPlayersTest, DropsThoseTheServerStoppedSending) {
    using packets::VWAvatarsPacket;
    advance(1);
    hear(1, 0);
    advance(1 + VWAvatarsPacket::kForgetAfterTicks);
    EXPECT_NEAR(graces_metres(), static_cast<float>(VWAvatarsPacket::kMaxTicksBetweenUpdates), 0.001F);
    advance(2 + VWAvatarsPacket::kForgetAfterTicks);
    EXPECT_TRUE(others_.in_view().empty());
}

TEST_F(OtherPlayersTest, AnAbsurdSpeedTakesNobodyAway) {
    advance(1);
    others_.heard_of(std::vector<wire::AvatarState>{{2, 0, kPlace, {1e38F, 1e38F, 0}, 0, 1}}, kSelf, 1);
    advance(5);
    EXPECT_EQ(graces_metres(), 0.0F);
}

}  // namespace
}  // namespace vw::client
