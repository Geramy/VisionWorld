#include <VWShared/Packets/Movement/VWMovePacket.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Land/CityGrid.hpp>

#include <gtest/gtest.h>

#include <limits>
#include <type_traits>

namespace vw::packets {
namespace {

const auto kPlace = land::CityGrid{}.place(-3, 12, {1.5F, -20.0F, 1023.5F});

constexpr float kNan = std::numeric_limits<float>::quiet_NaN();

wire::Move move_to(const wire::WorldPosition& position, wire::Vec3 velocity = {},
                   float yaw = 0.0F) {
    return {7, 1000, position, velocity, yaw};
}

std::optional<VWMovePacket> round_trip(const VWMovePacket& packet) {
    const auto frame = packet.to_frame();
    return VWMovePacket::parse(ByteView{frame}.subspan(1));
}

TEST(VWMovePacketTest, KeepsEveryValue) {
    const auto parsed = round_trip(VWMovePacket{move_to(kPlace, {4, 5, 6}, 0.25F)});

    ASSERT_TRUE(parsed);
    const auto& move = parsed->move();
    EXPECT_EQ(move.sequence(), 7U);
    EXPECT_EQ(move.client_time_ms(), 1000U);
    EXPECT_EQ(move.position(), kPlace);
    EXPECT_EQ(move.velocity().y(), 5.0F);
    EXPECT_EQ(move.yaw(), 0.25F);
}

TEST(VWMovePacketTest, FrameIsTheIdAndAFixedStruct) {
    EXPECT_EQ(VWMovePacket{move_to(kPlace)}.to_frame().size(), 1 + sizeof(wire::Move));
    EXPECT_EQ(sizeof(wire::Move), 48U);
    EXPECT_FALSE(std::is_polymorphic_v<VWMovePacket>);
}

TEST(VWMovePacketTest, RejectsEveryWrongLength) {
    auto bytes = VWMovePacket{move_to(kPlace)}.to_frame();
    bytes.erase(bytes.begin());
    bytes.push_back(std::byte{0});
    for (std::size_t size = 0; size <= bytes.size(); ++size) {
        const bool accepted = VWMovePacket::parse(ByteView{bytes}.first(size)).has_value();
        EXPECT_EQ(accepted, size == sizeof(wire::Move)) << size;
    }
}

TEST(VWMovePacketTest, RejectsValuesOutOfRange) {
    constexpr auto kFar = std::numeric_limits<std::int64_t>::min();
    EXPECT_TRUE(round_trip(VWMovePacket{move_to(kPlace)}));
    EXPECT_FALSE(round_trip(VWMovePacket{move_to({kFar, 0, 0})}));
    EXPECT_FALSE(round_trip(VWMovePacket{move_to({0, 0, 1})})) << "the middle of the planet";
    EXPECT_FALSE(round_trip(VWMovePacket{move_to(kPlace, {0, 0, kNan})}));
    EXPECT_FALSE(round_trip(VWMovePacket{move_to(kPlace, {}, kNan)}));
}

}  // namespace
}  // namespace vw::packets
