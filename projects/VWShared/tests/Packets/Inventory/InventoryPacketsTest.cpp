#include <VWShared/Inventory/SmallContent.hpp>
#include <VWShared/Packets/Inventory/VWInventoryContentPacket.hpp>
#include <VWShared/Packets/Inventory/VWInventoryLookPacket.hpp>
#include <VWShared/Packets/Inventory/VWInventoryReadPacket.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

using namespace inventory;

template <typename Packet>
std::optional<Packet> sent(const Packet& packet) {
    const auto frame = packet.to_frame();
    return Packet::parse(ByteView{frame}.subspan(1));
}

TEST(InventoryPacketsTest, ALookSurvivesTheTrip) {
    for (const InventoryLook& what : std::initializer_list<InventoryLook>{
             LookAway{}, OpenFolder{EntryId{77}}, OpenFolder{}, SearchFor{"chair"}, SearchFor{}}) {
        const auto packet = sent(VWInventoryLookPacket{5, what});
        ASSERT_TRUE(packet);
        EXPECT_EQ(packet->request(), 5U);
        EXPECT_EQ(packet->what(), what);
    }
    const std::string too_long(VWInventoryLookPacket::kMaxSearchBytes + 1, 'x');
    EXPECT_FALSE(sent(VWInventoryLookPacket{5, SearchFor{too_long}}));
}

TEST(InventoryPacketsTest, AContentAndItsQuestionSurviveTheTrip) {
    const auto question = sent(VWInventoryReadPacket{8, EntryId{100}});
    ASSERT_TRUE(question);
    EXPECT_EQ(question->request(), 8U);
    EXPECT_EQ(question->item(), EntryId{100});
    for (const std::size_t size : {std::size_t{0}, SmallContent::kMaxBytes}) {
        const ByteBuffer bytes(size, std::byte{7});
        const auto answer = sent(VWInventoryContentPacket{8, bytes});
        ASSERT_TRUE(answer);
        EXPECT_EQ(answer->request(), 8U);
        EXPECT_EQ(answer->bytes(), bytes);
    }
    EXPECT_FALSE(sent(VWInventoryContentPacket{8, ByteBuffer(SmallContent::kMaxBytes + 1)}));
}

}  // namespace
}  // namespace vw::packets
