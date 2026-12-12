#include <VWShared/Packets/Session/VWWelcomePacket.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

std::optional<VWWelcomePacket> round_trip(std::uint16_t tick_rate_hz, float x) {
    const VWWelcomePacket packet{PlayerId{42}, tick_rate_hz, {1, -2, wire::Vec3{x, 5, 6}}};
    const auto frame = packet.to_frame();
    return VWWelcomePacket::parse(ByteView{frame}.subspan(1));
}

TEST(VWWelcomePacketTest, KeepsEveryValue) {
    const auto parsed = round_trip(30, 4.0F);
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->player(), PlayerId{42});
    EXPECT_EQ(parsed->tick_rate_hz(), 30U);
    EXPECT_EQ(parsed->spawn().sector_x(), 1);
    EXPECT_EQ(parsed->spawn().sector_z(), -2);
    EXPECT_EQ(parsed->spawn().local().x(), 4.0F);
}

TEST(VWWelcomePacketTest, RejectsValuesOutOfRange) {
    EXPECT_FALSE(round_trip(0, 4.0F));
    EXPECT_FALSE(round_trip(30, 5000.0F));
}

}  // namespace
}  // namespace vw::packets
