#include "../Support/InventoryFixture.hpp"

#include <VWInventory/Office/InventoryLedger.hpp>
#include <VWInventory/Storage/MemoryInventoryStore.hpp>

namespace vw::inventory {
namespace {

using land::Saving;
using Rules = InventoryRules;

class MemoryInventoryStoreTest : public testing::Test {
protected:
    template <typename... Wanted, typename... Given>
    InventoryLedger::Change run(InventoryLedger& ledger,
                                Rules::Result (Rules::*rule)(Wanted...) const,
                                const Given&... given) {
        auto edits = (Rules{ledger.base(kNow, {})}.*rule)(given...);
        EXPECT_TRUE(edits);
        return ledger.add(Ticket{}, *std::move(edits), ++mark_);
    }

    MemoryInventoryStore store_;
    std::uint64_t mark_ = 0;
};

TEST_F(MemoryInventoryStoreTest, GivesBackWhatWasSaved) {
    InventoryLedger ledger{kAnn, *store_.load(kAnn)};
    const auto note = run(ledger, &Rules::keep, kTop, EntryKind::Note, "List", text("Milk"));
    ASSERT_EQ(store_.save(*note), Saving::Saved);
    EXPECT_EQ(store_.save(*note), Saving::Saved) << "the same again changes nothing";

    const auto stored = *store_.load(kAnn);
    EXPECT_EQ(stored.entries, note->edits.entries.put);
    EXPECT_EQ(stored.stamp, note->after);
    EXPECT_EQ(store_.read(*stored.entries.front().content), text("Milk"));
    EXPECT_TRUE(store_.load(kBob)->entries.empty());

    InventoryLedger again{kAnn, stored};
    const auto folder = run(again, &Rules::make_folder, kTop, "New");
    EXPECT_GT(folder->edits.entries.put.front().id, stored.entries.front().id);
}

TEST_F(MemoryInventoryStoreTest, OnlyOneOfTwoServersGetsThrough) {
    InventoryLedger one{kAnn, *store_.load(kAnn)};
    InventoryLedger other{kAnn, *store_.load(kAnn)};
    const auto mine = run(one, &Rules::make_folder, kTop, "Mine");
    const auto theirs = run(other, &Rules::make_folder, kTop, "Theirs");
    const auto after_theirs = run(other, &Rules::make_folder, kTop, "And another");
    ASSERT_EQ(store_.save(*mine), Saving::Saved);
    EXPECT_EQ(store_.save(*theirs), Saving::Overtaken);
    EXPECT_EQ(store_.save(*after_theirs), Saving::Overtaken)
        << "version 1 is stored, but not the one that this was built on";
    EXPECT_EQ(store_.load(kAnn)->entries.size(), 1U);
}

TEST_F(MemoryInventoryStoreTest, ContentsStayAsLongAsSomeoneHasThem) {
    InventoryLedger ann{kAnn, *store_.load(kAnn)};
    InventoryLedger bob{kBob, *store_.load(kBob)};
    for (auto* ledger : {&ann, &bob}) {
        ASSERT_EQ(store_.save(*run(*ledger, &Rules::keep, kTop, EntryKind::Note, "A", text("Same"))),
                  Saving::Saved);
    }
    EXPECT_EQ(store_.content_count(), 1U);
    const auto note = *ann.tree().children_of(kTop).begin();
    ASSERT_EQ(store_.save(*run(ann, &Rules::write, note, text("Other"))), Saving::Saved);
    EXPECT_EQ(store_.content_count(), 2U);
    ASSERT_EQ(store_.save(*run(ann, &Rules::throw_away, Rules::Ids{note})), Saving::Saved);
    ASSERT_EQ(store_.save(*run(ann, &Rules::empty_trash)), Saving::Saved);
    EXPECT_EQ(store_.content_count(), 1U);
    EXPECT_EQ(store_.read(ContentHash::of(text("Same"))), text("Same"));
    EXPECT_EQ(store_.read(ContentHash::of(text("Other"))), ByteBuffer{});
}

TEST_F(MemoryInventoryStoreTest, NothingOfSomeoneWhoIsNoMoreStays) {
    InventoryLedger ann{kAnn, *store_.load(kAnn)};
    InventoryLedger bob{kBob, *store_.load(kBob)};
    ASSERT_EQ(store_.save(*run(ann, &Rules::keep, kTop, EntryKind::Note, "A", text("Hers"))),
              Saving::Saved);
    ASSERT_EQ(store_.save(*run(bob, &Rules::keep, kTop, EntryKind::Note, "B", text("His"))),
              Saving::Saved);
    const auto note = *ann.tree().children_of(kTop).begin();
    ASSERT_EQ(store_.save(*run(ann, &Rules::give, Rules::Ids{note}, kBob)), Saving::Saved);

    EXPECT_TRUE(store_.clear_after(kAnn));
    EXPECT_TRUE(store_.load(kAnn)->entries.empty());
    EXPECT_TRUE(store_.load(kBob)->gifts.empty());
    EXPECT_EQ(store_.load(kBob)->entries.size(), 1U);
    EXPECT_EQ(store_.content_count(), 1U);
}

TEST_F(MemoryInventoryStoreTest, WhatHasNoCopyGoesBackToItsGiver) {
    InventoryLedger ann{kAnn, *store_.load(kAnn)};
    const auto note = run(ann, &Rules::keep, kTop, EntryKind::Note, "A", text("Hers"));
    ASSERT_EQ(store_.save(*note), Saving::Saved);
    const auto given = run(ann, &Rules::give,
                           Rules::Ids{note->edits.entries.put.front().id}, kBob);
    auto moved = *given;
    moved.edits.given->is_moved = true;
    ASSERT_EQ(store_.save(moved), Saving::Saved);

    EXPECT_TRUE(store_.clear_after(kBob));
    const auto back = store_.load(kAnn)->gifts;
    ASSERT_EQ(back.size(), 1U);
    EXPECT_TRUE(back.front().is_back);
    EXPECT_EQ(store_.content_count(), 1U);
}

}  // namespace
}  // namespace vw::inventory
