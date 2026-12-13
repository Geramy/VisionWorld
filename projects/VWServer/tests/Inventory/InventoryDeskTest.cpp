#include "InventoryHall.hpp"

#include <VWSchemas/inventory/PlaceMark_generated.h>

namespace vw::server {
namespace {

using namespace inventory;
using land::Refusal;

using InventoryDeskTest = InventoryHall;

TEST_F(InventoryDeskTest, EveryoneStartsWithTheSameFolders) {
    look(kAnn, OpenFolder{});
    EXPECT_EQ(screen(kAnn).names(), (Names{"Things", "Looks", "Clothes", "Pictures", "Notes",
                                           "Places", "Scripts", "Scans", "Trash"}));
    EXPECT_TRUE(screen(kAnn).is_complete);
    EXPECT_EQ(heard(kAnn).inventory_pages.size(), 1U);
    pass(10);
    EXPECT_EQ(heard(kAnn).inventory_pages.size(), 1U) << "nothing new";
}

TEST_F(InventoryDeskTest, KeepsANoteAndReadsItBack) {
    const auto note = make(kAnn, KeepItem{kNotes, EntryKind::Note, "List", text("Milk")});
    look(kAnn, OpenFolder{kNotes});
    EXPECT_EQ(screen(kAnn).names(), Names{"List"});
    EXPECT_EQ(screen(kAnn).way, "/Notes");
    EXPECT_EQ(screen(kAnn).entries.at(note).maker, "") << "it is Ann's own";

    EXPECT_EQ(ask(kAnn, WriteItem{note, text("Milk, eggs")}).refusal(), std::nullopt);
    hall_->hear(transport_, *sessions_.find(kAnn), packets::VWInventoryReadPacket{7, note}, now_);
    pass();
    EXPECT_EQ(heard(kAnn).contents.at(7), text("Milk, eggs"));

    hall_->hear(transport_, *sessions_.find(kBob), packets::VWInventoryReadPacket{8, note}, now_);
    pass();
    EXPECT_FALSE(heard(kBob).contents.contains(8)) << "nobody reads what is another's";
    EXPECT_EQ(heard(kBob).answers.at(8).refusal(), Refusal::NoSuchEntry);
}

TEST_F(InventoryDeskTest, APlaceIsWhereTheServerSeesThePlayer) {
    stand(kAnn, {3, 4, wire::Vec3{5, 6, 7}});
    const auto place = make(kAnn, KeepThisPlace{kPlaces, "Beach"});
    hall_->hear(transport_, *sessions_.find(kAnn), packets::VWInventoryReadPacket{7, place}, now_);
    pass();
    const auto mark =
        packets::StructPayload<wire::PlaceMark>::read_exact(heard(kAnn).contents.at(7));
    ASSERT_TRUE(mark);
    EXPECT_EQ(mark->position().sector_x(), 3);
    EXPECT_EQ(mark->position().local().z(), 7.0F);
}

TEST_F(InventoryDeskTest, SaysWhyNot) {
    EXPECT_EQ(ask(kAnn, RenameEntry{kNotes, "Mine"}).refusal(), Refusal::HomeFolder);
    EXPECT_EQ(ask(kAnn, RenameEntry{EntryId{12'345}, "Mine"}).refusal(), Refusal::NoSuchEntry);
    const auto note = make(kAnn, KeepItem{kNotes, EntryKind::Note, "List", text("Milk")});
    EXPECT_EQ(ask(kBob, ThrowAway{{note}}).refusal(), Refusal::NoSuchEntry);
    EXPECT_EQ(ask(kAnn, KeepItem{kNotes, EntryKind::Thing, "Crown", text("gold")}).refusal(),
              Refusal::BadContent)
        << "nobody makes up a thing";
}

TEST_F(InventoryDeskTest, AGuestHasNoInventory) {
    constexpr PeerId kGuest{9};
    sessions_.join(kGuest, "Guest", kSpawn, now_);
    EXPECT_EQ(ask(kGuest, MakeFolder{kTop, "House"}).refusal(), Refusal::NoSuchPerson);
    look(kGuest, OpenFolder{});
    EXPECT_TRUE(heard(kGuest).inventory_pages.empty());
}

TEST_F(InventoryDeskTest, TakesOnlySoManyRequestsAtOnce) {
    for (std::size_t i = 0; i < world_rules_.inventory_requests_in_a_row; ++i) {
        send(kAnn, EmptyTrash{});
        pass(1);
        now_ -= std::chrono::milliseconds{100};
    }
    const auto more = send(kAnn, EmptyTrash{});
    EXPECT_EQ(heard(kAnn).answers.at(more).refusal(), Refusal::TooOften);
    const auto of_bob = send(kBob, MakeFolder{kTop, "House"});
    pass();
    EXPECT_EQ(heard(kBob).answers.at(of_bob).refusal(), std::nullopt);
}

TEST_F(InventoryDeskTest, NothingIsLostWhenSomeoneLeavesInTheMiddle) {
    send(kAnn, KeepItem{kNotes, EntryKind::Note, "List", text("Milk")});
    pass();
    send(kAnn, KeepItem{kNotes, EntryKind::Note, "More", text("Eggs")});
    hall_->left(kAnn);
    pass();
    look(kAnn, OpenFolder{kNotes});
    EXPECT_EQ(screen(kAnn).names(), (Names{"List", "More"}));
}

TEST_F(InventoryDeskTest, KeepsEverythingForTheNextServer) {
    const auto folder = make(kAnn, MakeFolder{kTop, "House"});
    ASSERT_TRUE(hall_->finish(std::chrono::seconds{10}));
    hall_ = std::make_unique<Hall>(things_, world_rules_);
    look(kAnn, OpenFolder{folder});
    EXPECT_EQ(screen(kAnn).way, "/House");
}

}  // namespace
}  // namespace vw::server
