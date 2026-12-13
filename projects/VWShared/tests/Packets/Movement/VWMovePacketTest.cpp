#include <VWShared/Packets/Movement/VWMovePacket.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <limits>
#include <type_traits>

namespace vw::packets {
namespace {

constexpr float kNan = std::numeric_limits<float>::quiet_NaN();

wire::Move move_to(wire::Vec3 local, wire::Vec3 velocity = {}, float yaw = 0.0F) {
    return {7, 1000, wire::WorldPosition{-3, 12, local}, velocity, yaw};
}

std::optional<VWMovePacket> round_trip(const VWMovePacket& packet) {
    const auto frame = packet.to_frame();
    return VWMovePacket::parse(ByteView{frame}.subspan(1));
}

TEST(VWMovePacketTest, KeepsEveryValue) {
    const auto parsed = round_trip(VWMovePacket{move_to({1.5F, -20.0F, 1023.5F}, {4, 5, 6}, 0.25F)});

    ASSERT_TRUE(parsed);
    const auto& move = parsed->move();
    EXPECT_EQ(move.sequence(), 7U);
    EXPECT_EQ(move.client_time_ms(), 1000U);
    EXPECT_EQ(move.position().sector_x(), -3);
    EXPECT_EQ(move.position().sector_z(), 12);
    EXPECT_EQ(move.position().local().x(), 1.5F);
    EXPECT_EQ(height_of(move.position()), -20.0F);
    EXPECT_EQ(move.position().local().z(), 1023.5F);
    EXPECT_EQ(move.velocity().y(), 5.0F);
    EXPECT_EQ(move.yaw(), 0.25F);
}

TEST(VWMovePacketTest, FrameIsTheIdAndAFixedStruct) {
    EXPECT_EQ(VWMovePacket{move_to({})}.to_frame().size(), 1 + sizeof(wire::Move));
    EXPECT_EQ(sizeof(wire::Move), 44U);
    EXPECT_FALSE(std::is_polymorphic_v<VWMovePacket>);
}

TEST(VWMovePacketTest, RejectsEveryWrongLength) {
    const ByteBuffer bytes(sizeof(wire::Move) + 1);
    for (std::size_t size = 0; size <= bytes.size(); ++size) {
        const bool accepted = VWMovePacket::parse(ByteView{bytes}.first(size)).has_value();
        EXPECT_EQ(accepted, size == sizeof(wire::Move)) << size;
    }
}

TEST(VWMovePacketTest, RejectsValuesOutOfRange) {
    EXPECT_FALSE(round_trip(VWMovePacket{move_to({kNan, 0, 0})}));
    EXPECT_FALSE(round_trip(VWMovePacket{move_to({0, std::numeric_limits<float>::infinity(), 0})}));
    EXPECT_FALSE(round_trip(VWMovePacket{move_to({-0.5F, 0, 0})}));
    EXPECT_FALSE(round_trip(VWMovePacket{move_to({0, 0, 1024.0F})}));
    EXPECT_FALSE(round_trip(VWMovePacket{move_to({}, {0, 0, kNan})}));
    EXPECT_FALSE(round_trip(VWMovePacket{move_to({}, {}, kNan)}));
}

}  // namespace
}  // namespace vw::packets
