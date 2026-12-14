#include <VWShared/Packets/Movement/VWMovePacket.hpp>
#include <VWShared/Packets/Movement/VWSecondJumpMovePacket.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <limits>

namespace vw::packets {
namespace {

const auto kPlace = position_of(globe::Place::above({0.0, 0.0, 1.0}, 0.75));

TEST(VWSecondJumpMovePacketTest, KeepsMoveAndAgeWithItsOwnId) {
    const wire::Move move{7, 1000, kPlace, {4, 5, 6}, 0.25F};
    const auto frame = VWSecondJumpMovePacket{move, 395, 99}.to_frame();
    EXPECT_EQ(frame.front(), static_cast<std::byte>(PacketId::SecondJumpMove));
    EXPECT_EQ(frame.size(), 1 + sizeof(wire::SecondJumpMove));
    const auto parsed = VWSecondJumpMovePacket::parse(ByteView{frame}.subspan(1));
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->move().position(), kPlace);
    EXPECT_EQ(parsed->move().sequence(), 7U);
    EXPECT_EQ(parsed->move().client_time_ms(), 1000U);
    EXPECT_EQ(parsed->move().velocity().y(), 5.0F);
    EXPECT_EQ(parsed->move().yaw(), 0.25F);
    EXPECT_EQ(parsed->first_arc_ms(), 395U);
    EXPECT_EQ(parsed->jump_age_ms(), 99U);
    EXPECT_FALSE(VWMovePacket::parse(ByteView{frame}.subspan(1)));
}

TEST(VWSecondJumpMovePacketTest, RefusesWrongLengthsAndInvalidMovement) {
    const wire::Move move{7, 1000, kPlace, {}, 0};
    auto frame = VWSecondJumpMovePacket{move, 395, 0}.to_frame();
    auto payload = ByteView{frame}.subspan(1);
    for (std::size_t size = 0; size < payload.size(); ++size) {
        EXPECT_FALSE(VWSecondJumpMovePacket::parse(payload.first(size))) << size;
    }
    frame.push_back(std::byte{});
    EXPECT_FALSE(VWSecondJumpMovePacket::parse(ByteView{frame}.subspan(1)));

    constexpr auto nan = std::numeric_limits<float>::quiet_NaN();
    const auto broken = VWSecondJumpMovePacket{{7, 1000, kPlace, {}, nan}, 395, 99}.to_frame();
    EXPECT_FALSE(VWSecondJumpMovePacket::parse(ByteView{broken}.subspan(1)));
    const auto without_first = VWSecondJumpMovePacket{move, 0, 40}.to_frame();
    EXPECT_FALSE(VWSecondJumpMovePacket::parse(ByteView{without_first}.subspan(1)));
}

}  // namespace
}  // namespace vw::packets
