#include <VWShared/Packets/Movement/VWAvatarsPacket.hpp>

#include <VWShared/Land/CityGrid.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

wire::AvatarState avatar(std::uint64_t id, float scale = 1.0F) {
    return {id, 3, land::CityGrid{}.place(0, 0, {}), {}, 0.5F, scale};
}

std::optional<VWAvatarsPacket> round_trip(const VWAvatarsPacket& packet) {
    const auto frame = packet.to_frame();
    return VWAvatarsPacket::parse(ByteView{frame}.subspan(1));
}

TEST(VWAvatarsPacketTest, KeepsEveryAvatar) {
    const auto parsed = round_trip({77, {avatar(1), avatar(2, 20.0F)}});
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->server_tick(), 77U);
    ASSERT_EQ(parsed->avatars().size(), 2U);
    EXPECT_EQ(parsed->avatars()[1].player_id(), 2U);
    EXPECT_EQ(parsed->avatars()[1].scale(), 20.0F);
}

TEST(VWAvatarsPacketTest, AlwaysFitsOneDatagram) {
    const VWAvatarsPacket crowded{1, std::vector(500, avatar(1))};
    EXPECT_EQ(crowded.avatars().size(), VWAvatarsPacket::kMaxAvatars);
    EXPECT_LE(crowded.to_frame().size(), kMaxUnreliableFrameBytes);
    EXPECT_TRUE(round_trip(crowded));
}

TEST(VWAvatarsPacketTest, RejectsAWrongCountAndBadValues) {
    const auto frame = VWAvatarsPacket{1, {avatar(1), avatar(2)}}.to_frame();
    const auto payload = ByteView{frame}.subspan(1);
    for (std::size_t size = 0; size < payload.size(); ++size) {
        EXPECT_FALSE(VWAvatarsPacket::parse(payload.first(size))) << size;
    }
    EXPECT_FALSE(round_trip({1, {avatar(1, 0.0F)}}));
}

}  // namespace
}  // namespace vw::packets
