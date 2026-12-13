#include <VWShared/Packets/Inventory/VWInventoryRequestPacket.hpp>

#include <VWShared/Inventory/SmallContent.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

using namespace inventory;
using Packet = VWInventoryRequestPacket;

std::optional<Packet> sent(const InventoryRequest& deed) {
    const auto frame = Packet{7, deed}.to_frame();
    return Packet::parse(ByteView{frame}.subspan(1));
}

TEST(VWInventoryRequestPacketTest, EveryDeedSurvivesTheTrip) {
    const std::vector<EntryId> some{EntryId{100}, EntryId{0xFFFF'FFFF'FFFF'FFFFU}};
    const ByteBuffer words{std::byte{'M'}, std::byte{0}};
    for (const InventoryRequest& deed : std::initializer_list<InventoryRequest>{
             MakeFolder{EntryId{5}, "House"}, KeepItem{EntryId{5}, EntryKind::Note, "List", words},
             KeepItem{EntryId{5}, EntryKind::Note, "", {}}, KeepThisPlace{EntryId{6}, "Beach"},
             WriteItem{EntryId{101}, words}, RenameEntry{EntryId{101}, "Other"},
             MoveEntries{some, EntryId{1}}, CopyEntries{some, kTop},
             LetNextOwner{some, Rights{Right::Copy} | Right::GiveAway}, ThrowAway{some},
             RestoreEntries{some}, RemoveEntries{some}, RemoveEntries{}, EmptyTrash{},
             GiveEntries{some, PersonId{9}}, AnswerGift{GiftId{7}, true}, AnswerGift{}}) {
        const auto packet = sent(deed);
        ASSERT_TRUE(packet) << deed.index();
        EXPECT_EQ(packet->request(), 7U);
        EXPECT_EQ(packet->deed(), deed) << deed.index();
        EXPECT_TRUE(Packet::can_carry(deed)) << deed.index();
    }
}

TEST(VWInventoryRequestPacketTest, RefusesWhatIsOutOfRange) {
    const std::vector<EntryId> many(Packet::kMaxEntries + 1, EntryId{100});
    EXPECT_FALSE(sent(MoveEntries{many, kTop}));
    EXPECT_FALSE(sent(CopyEntries{many, kTop}));
    EXPECT_FALSE(sent(ThrowAway{many}));
    EXPECT_FALSE(sent(LetNextOwner{many, Rights::all()}));
    const ByteBuffer large(SmallContent::kMaxBytes + 1);
    EXPECT_FALSE(sent(KeepItem{kTop, EntryKind::Note, "Large", large}));
    EXPECT_FALSE(sent(WriteItem{EntryId{100}, large}));
    EXPECT_FALSE(sent(KeepItem{kTop, EntryKind{99}, "Strange", {}}));
    EXPECT_FALSE(Packet::can_carry(ThrowAway{many}));
    EXPECT_FALSE(Packet::can_carry(WriteItem{EntryId{100}, large}));
    EXPECT_FALSE(Packet::can_carry(MakeFolder{kTop, std::string(100'000, 'x')}));
}

TEST(VWInventoryRequestPacketTest, RefusesBrokenBytes) {
    const auto frame = Packet{7, MoveEntries{{EntryId{100}}, EntryId{5}}}.to_frame();
    const auto payload = ByteView{frame}.subspan(1);
    for (std::size_t length = 0; length < payload.size(); ++length) {
        EXPECT_FALSE(Packet::parse(payload.first(length))) << length;
    }
}

TEST(VWInventoryRequestPacketTest, RefusesAListThatBeginsInTheMiddleOfANumber) {
    // Four bytes later, the first number looks like the length and the rest like another one.
    const auto frame = Packet{7, ThrowAway{{EntryId{1}, EntryId{2}}}}.to_frame();
    const InventoryRequest moved = ThrowAway{{EntryId{2ULL << 32}}};
    for (std::size_t at = 1; at < frame.size(); ++at) {
        auto changed = frame;
        changed[at] = static_cast<std::byte>(std::to_integer<int>(changed[at]) + 4);
        const auto read = Packet::parse(ByteView{changed}.subspan(1));
        EXPECT_FALSE(read && read->deed() == moved) << at;
    }
}

}  // namespace
}  // namespace vw::packets
