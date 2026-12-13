#include <VWShared/Packets/Inventory/VWInventoryPagePacket.hpp>

#include <VWShared/Packets/Core/FrameLimits.hpp>

#include <gtest/gtest.h>

namespace vw::packets {
namespace {

using namespace inventory;
using Packet = VWInventoryPagePacket;

ShownEntry chair() {
    return {.entry = {.id = EntryId{100},
                      .folder = EntryId{1},
                      .kind = EntryKind::Thing,
                      .name = "Chair",
                      .made_at = land::Time{std::chrono::seconds{5}},
                      .changed_at = land::Time{std::chrono::seconds{6}},
                      .maker = PersonId{9},
                      .allowed = Rights{Right::Copy} | Right::GiveAway,
                      .next_owner = Right::GiveAway},
            .maker = "Bob",
            .lies_in = "Things"};
}

std::optional<Packet> sent(const InventoryPage& page) {
    const auto frame = Packet{page}.to_frame();
    return Packet::parse(ByteView{frame}.subspan(1));
}

TEST(VWInventoryPagePacketTest, SurvivesTheTrip) {
    const InventoryPage page{.look = 3,
                             .version = 1ULL << 40U,
                             .starts_over = true,
                             .is_complete = true,
                             .path = {{EntryId{1}, "Things"}, {EntryId{101}, "Garden"}},
                             .put = {chair()},
                             .gone = {EntryId{102}}};
    ASSERT_TRUE(sent(page));
    EXPECT_EQ(sent(page)->page(), page);
    ASSERT_TRUE(sent({}));
    EXPECT_EQ(sent({})->page(), InventoryPage{});
}

TEST(VWInventoryPagePacketTest, AFullPageFitsInAFrame) {
    const std::string longest(64, 'x');
    auto entry = chair();
    entry.entry.name = entry.maker = entry.lies_in = longest;
    InventoryPage page;
    page.path.assign(Packet::kMaxSteps, {EntryId{1}, longest});
    page.put.assign(Packet::kMaxPut, entry);
    page.gone.assign(Packet::kMaxGone, EntryId{1});
    EXPECT_LE(Packet{page}.to_frame().size(), kMaxReliableFrameBytes);
    EXPECT_TRUE(sent(page));

    page.put.push_back(entry);
    EXPECT_FALSE(sent(page));
}

TEST(VWInventoryPagePacketTest, RefusesAKindThatNobodyKnows) {
    InventoryPage page;
    page.put = {chair()};
    page.put.front().entry.kind = EntryKind{99};
    EXPECT_FALSE(sent(page));
}

}  // namespace
}  // namespace vw::packets
