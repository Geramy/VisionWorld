#include <VWShared/Packets/Session/VWWelcomePacket.hpp>

#include <VWShared/Land/CityGrid.hpp>

#include <gtest/gtest.h>

#include <limits>

namespace vw::packets {
namespace {

const auto kSpawn = land::CityGrid{}.place(1, -2, {4, 5, 6});

std::optional<VWWelcomePacket> round_trip(std::uint16_t tick_rate_hz,
                                          const wire::WorldPosition& spawn, float yaw = 0) {
    const VWWelcomePacket packet{PlayerId{42}, tick_rate_hz, spawn,
                                 PersonId{7}, yaw};
    const auto frame = packet.to_frame();
    return VWWelcomePacket::parse(ByteView{frame}.subspan(1));
}

TEST(VWWelcomePacketTest, KeepsEveryValue) {
    const auto parsed = round_trip(30, kSpawn, 1.5F);
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->player(), PlayerId{42});
    EXPECT_EQ(parsed->tick_rate_hz(), 30U);
    EXPECT_EQ(parsed->spawn(), kSpawn);
    EXPECT_EQ(parsed->person(), PersonId{7});
    EXPECT_EQ(parsed->yaw(), 1.5F);
}

TEST(VWWelcomePacketTest, RejectsValuesOutOfRange) {
    EXPECT_FALSE(round_trip(0, kSpawn));
    EXPECT_FALSE(round_trip(30, {5, 6, 7}));
    EXPECT_FALSE(round_trip(30, kSpawn, std::numeric_limits<float>::quiet_NaN()));
}

}  // namespace
}  // namespace vw::packets
