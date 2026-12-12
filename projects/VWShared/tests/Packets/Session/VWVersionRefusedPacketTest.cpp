#include <VWShared/Packets/Session/VWVersionRefusedPacket.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

// Apps of any age have to read it. If this fails, undo the change instead of the test.
TEST(VWVersionRefusedPacketTest, HasTheSameBytesForever) {
    const ByteBuffer expected{std::byte{0x07}, std::byte{0x04}, std::byte{0x03}, std::byte{0x02},
                              std::byte{0x01}};
    const auto frame = VWVersionRefusedPacket{0x01020304}.to_frame();
    EXPECT_EQ(ByteBuffer(frame.begin(), frame.end()), expected);

    const auto parsed = VWVersionRefusedPacket::parse(ByteView{frame}.subspan(1));
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->server_version(), 0x01020304U);
}

}  // namespace
}  // namespace vw::packets
