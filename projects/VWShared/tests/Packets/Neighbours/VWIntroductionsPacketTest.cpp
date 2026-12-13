#include <VWShared/Packets/Neighbours/VWIntroductionsPacket.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

ByteView payload_of(const ByteBuffer& frame) { return ByteView{frame}.subspan(1); }

TEST(VWIntroductionsPacketTest, KeepsLetterAndSignature) {
    const VWIntroductionsPacket packet{{std::byte{1}, std::byte{2}}, {7, 8, 9}};
    const auto read = VWIntroductionsPacket::parse(payload_of(packet.to_frame()));
    ASSERT_TRUE(read);
    EXPECT_EQ(read->letter(), packet.letter());
    EXPECT_EQ(read->signature(), packet.signature());
}

TEST(VWIntroductionsPacketTest, RefusesWhatNobodySends) {
    EXPECT_FALSE(VWIntroductionsPacket::parse({}));
    const auto read = [](std::size_t bytes) {
        const VWIntroductionsPacket packet{ByteBuffer(bytes), {}};
        return VWIntroductionsPacket::parse(payload_of(packet.to_frame())).has_value();
    };
    EXPECT_FALSE(read(0));
    EXPECT_TRUE(read(VWIntroductionsPacket::kMaxLetterBytes));
    EXPECT_FALSE(read(VWIntroductionsPacket::kMaxLetterBytes + 1));
}

}  // namespace
}  // namespace vw::packets
