#include "../Core/RoundTrip.hpp"

#include <VWShared/Chat/MessageText.hpp>
#include <VWShared/Packets/Chat/VWChatSendPacket.hpp>

namespace vw::packets {
namespace {

TEST(VWChatSendPacketTest, ArrivesAsItWas) {
    for (const auto& audience : std::initializer_list<chat::Audience>{
             chat::Nearby{}, PersonId{~std::uint64_t{0}}, GroupId{4}}) {
        const VWChatSendPacket packet{9, audience, "Hello!\n東京"};
        const auto arrived = round_trip(packet);
        ASSERT_TRUE(arrived);
        EXPECT_EQ(arrived->request(), 9U);
        EXPECT_EQ(arrived->audience(), audience);
        EXPECT_EQ(arrived->text(), packet.text());
        expect_harmless(packet);
    }
}

TEST(VWChatSendPacketTest, OnlyPlainTextOfALimitedLengthIsRead) {
    const auto is_read = [](const std::string& text) {
        return round_trip(VWChatSendPacket{1, chat::Nearby{}, text}).has_value();
    };
    EXPECT_FALSE(is_read(""));
    EXPECT_FALSE(is_read("   "));
    EXPECT_FALSE(is_read("a\u202E"));
    EXPECT_FALSE(is_read("a\xFF"));
    EXPECT_TRUE(is_read(std::string(chat::MessageText::kMostCharacters, 'a')));
    EXPECT_FALSE(is_read(std::string(chat::MessageText::kMostCharacters + 1, 'a')));
    std::string faces;
    for (std::size_t i = 0; i < chat::MessageText::kMostCharacters; ++i) {
        faces += "\U0001F600";
    }
    EXPECT_TRUE(is_read(faces));
}

}  // namespace
}  // namespace vw::packets
