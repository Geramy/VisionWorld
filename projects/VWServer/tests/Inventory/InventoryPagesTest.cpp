#include "InventoryHall.hpp"

#include <VWShared/Packets/Inventory/VWInventoryPagePacket.hpp>

namespace vw::server {
namespace {

using namespace inventory;

class InventoryPagesTest : public InventoryHall {
protected:
    /// As if the player had gathered them for years.
    void fill(PeerId peer, std::uint64_t count) {
        InventoryEdits edits;
        for (std::uint64_t i = 0; i < count; ++i) {
            edits.entries.put.push_back({.id = EntryId{100 + i},
                                         .folder = kNotes,
                                         .kind = EntryKind::Note,
                                         .name = "Note " + std::to_string(i),
                                         .maker = person(peer)});
        }
        const InventoryChange change{.owner = person(peer),
                                     .before = {},
                                     .after = {.version = 1, .mark = 1},
                                     .last_id = 100 + count,
                                     .edits = std::move(edits),
                                     .released = {}};
        ASSERT_EQ(things_->save(change), land::Saving::Saved);
    }
};

TEST_F(InventoryPagesTest, ALargeFolderComesInParts) {
    constexpr std::uint64_t kCount = 10'000;
    fill(kAnn, kCount);
    look(kAnn, OpenFolder{kNotes});
    EXPECT_FALSE(screen(kAnn).is_complete);
    pass(20);
    EXPECT_TRUE(screen(kAnn).is_complete);
    EXPECT_EQ(screen(kAnn).entries.size(), kCount);

    const auto before = heard(kAnn).inventory_pages.size();
    ask(kAnn, RenameEntry{EntryId{4'000}, "Found me"});
    ASSERT_EQ(heard(kAnn).inventory_pages.size(), before + 1);
    EXPECT_EQ(heard(kAnn).inventory_pages.back().put.size(), 1U) << "only what changed";
    EXPECT_FALSE(heard(kAnn).inventory_pages.back().starts_over);
}

TEST_F(InventoryPagesTest, ChangesWhileAFolderArrivesAreNotLost) {
    fill(kAnn, 5'000);
    look(kAnn, OpenFolder{kNotes});
    ask(kAnn, RenameEntry{EntryId{101}, "Early"});
    ask(kAnn, RenameEntry{EntryId{5'000}, "Late"});
    ask(kAnn, ThrowAway{{EntryId{102}, EntryId{4'999}}});
    pass(20);
    const auto shown = screen(kAnn);
    EXPECT_TRUE(shown.is_complete);
    EXPECT_EQ(shown.entries.size(), 4'998U);
    EXPECT_EQ(shown.entries.at(EntryId{101}).entry.name, "Early");
    EXPECT_EQ(shown.entries.at(EntryId{5'000}).entry.name, "Late");
    EXPECT_FALSE(shown.entries.contains(EntryId{102}));
}

TEST_F(InventoryPagesTest, TwoHeadsetsOfOnePersonSeeTheSame) {
    constexpr PeerId kAnnsOther{7};
    ASSERT_TRUE(enter(kAnnsOther, PersonKey{{1}}, DeviceKey{7}));
    look(kAnn, OpenFolder{});
    look(kAnnsOther, OpenFolder{});
    const auto folder = make(kAnn, MakeFolder{kTop, "House"});
    EXPECT_EQ(screen(kAnnsOther).entries, screen(kAnn).entries);
    EXPECT_TRUE(screen(kAnnsOther).entries.contains(folder));
    EXPECT_EQ(heard(kAnnsOther).inventory_pages.back().version,
              heard(kAnn).inventory_pages.back().version);
    EXPECT_TRUE(heard(kBob).inventory_pages.empty());
}

TEST_F(InventoryPagesTest, AnEntryThatMovesLeavesOneFolderForTheOther) {
    const auto folder = make(kAnn, MakeFolder{kNotes, "Old"});
    const auto note = make(kAnn, KeepItem{kNotes, EntryKind::Note, "List", text("Milk")});
    look(kAnn, OpenFolder{kNotes});
    ask(kAnn, MoveEntries{{note}, folder});
    EXPECT_EQ(screen(kAnn).names(), Names{"Old"});
    look(kAnn, OpenFolder{folder});
    EXPECT_EQ(screen(kAnn).names(), Names{"List"});
    EXPECT_EQ(screen(kAnn).way, "/Notes/Old");

    ask(kAnn, RenameEntry{folder, "Older"});
    EXPECT_EQ(screen(kAnn).way, "/Notes/Older");
    EXPECT_EQ(screen(kAnn).names(), Names{"List"});
}

TEST_F(InventoryPagesTest, AFolderThatIsGoneLeadsBackToTheTop) {
    const auto folder = make(kAnn, MakeFolder{kTop, "House"});
    ask(kAnn, ThrowAway{{folder}});
    look(kAnn, OpenFolder{folder});
    EXPECT_EQ(screen(kAnn).way, "/Trash/House");
    ask(kAnn, EmptyTrash{});
    EXPECT_EQ(screen(kAnn).way, "");
    EXPECT_EQ(screen(kAnn).entries.size(), 9U);
}

TEST_F(InventoryPagesTest, SearchesEverywhereAndKeepsLooking) {
    const auto folder = make(kAnn, MakeFolder{kTop, "House"});
    make(kAnn, KeepItem{folder, EntryKind::Note, "House plan", text("Walls")});
    look(kAnn, SearchFor{"house"});
    EXPECT_EQ(screen(kAnn).entries.size(), 2U);
    const auto plan = make(kAnn, KeepItem{kNotes, EntryKind::Note, "HOUSES", text("Many")});
    ASSERT_TRUE(screen(kAnn).entries.contains(plan));
    EXPECT_EQ(screen(kAnn).entries.at(plan).lies_in, "Notes");

    look(kAnn, LookAway{});
    const auto before = heard(kAnn).inventory_pages.size();
    make(kAnn, MakeFolder{kTop, "House 2"});
    EXPECT_EQ(heard(kAnn).inventory_pages.size(), before);
}

}  // namespace
}  // namespace vw::server
