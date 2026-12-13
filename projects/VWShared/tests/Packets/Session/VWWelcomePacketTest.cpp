#include <VWShared/Packets/Session/VWWelcomePacket.hpp>

#include <gtest/gtest.h>

#include <limits>

namespace vw::packets {
namespace {

std::optional<VWWelcomePacket> round_trip(std::uint16_t tick_rate_hz, float x, float yaw = 0) {
    const VWWelcomePacket packet{PlayerId{42}, tick_rate_hz, {1, -2, wire::Vec3{x, 5, 6}},
                                 PersonId{7}, yaw};
    const auto frame = packet.to_frame();
    return VWWelcomePacket::parse(ByteView{frame}.subspan(1));
}

TEST(VWWelcomePacketTest, KeepsEveryValue) {
    const auto parsed = round_trip(30, 4.0F, 1.5F);
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->player(), PlayerId{42});
    EXPECT_EQ(parsed->tick_rate_hz(), 30U);
    EXPECT_EQ(parsed->spawn().sector_x(), 1);
    EXPECT_EQ(parsed->spawn().sector_z(), -2);
    EXPECT_EQ(parsed->spawn().local().x(), 4.0F);
    EXPECT_EQ(parsed->person(), PersonId{7});
    EXPECT_EQ(parsed->yaw(), 1.5F);
}

TEST(VWWelcomePacketTest, RejectsValuesOutOfRange) {
    EXPECT_FALSE(round_trip(0, 4.0F));
    EXPECT_FALSE(round_trip(30, 5000.0F));
    EXPECT_FALSE(round_trip(30, 4.0F, std::numeric_limits<float>::quiet_NaN()));
}

}  // namespace
}  // namespace vw::packets
