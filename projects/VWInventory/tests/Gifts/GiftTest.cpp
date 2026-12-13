#include "../Support/InventoryFixture.hpp"

#include <VWInventory/Office/InventoryLedger.hpp>
#include <VWInventory/Office/InventoryOffice.hpp>
#include <VWInventory/Storage/MemoryInventoryStore.hpp>

#include <memory>

namespace vw::inventory {
namespace {

using namespace std::chrono_literals;
using land::Refusal;
using Rules = InventoryRules;
using Ids = Rules::Ids;

using GiftRulesTest = InventoryFixture;

TEST_F(GiftRulesTest, WhatMayBeCopiedStaysWithTheGiver) {
    const auto house = folder("House");
    const auto list = note("List", house);
    EXPECT_EQ(run(&Rules::give, Ids{house}, kBob), std::nullopt);
    const auto& gift = last_.given;
    ASSERT_TRUE(gift);
    EXPECT_FALSE(gift->is_moved);
    EXPECT_TRUE(last_.entries.gone.empty());
    ASSERT_EQ(gift->entries.size(), 2U);
    EXPECT_EQ(gift->entries[0].folder, kTop);
    EXPECT_EQ(gift->entries[1].folder, gift->entries[0].id);
    EXPECT_EQ(gift->entries[1].content, at(list).content);
}

TEST_F(GiftRulesTest, OneOfAKindChangesHands) {
    const auto crown = gift("Crown", Right::GiveAway);
    EXPECT_EQ(run(&Rules::give, Ids{crown}, kBob), std::nullopt);
    EXPECT_TRUE(last_.given->is_moved);
    EXPECT_EQ(last_.entries.gone, Ids{crown});
}

TEST_F(GiftRulesTest, NotEverythingCanBeGiven) {
    const auto house = folder("House");
    gift("Secret", Right::Copy, house);
    const auto list = note("List");
    EXPECT_EQ(run(&Rules::give, Ids{house}, kBob), Refusal::RightNotHeld);
    EXPECT_EQ(run(&Rules::give, Ids{list}, kAnn), Refusal::NoSuchPerson);
    EXPECT_EQ(run(&Rules::give, Ids{list}, PersonId{}), Refusal::NoSuchPerson);
    EXPECT_EQ(run(&Rules::give, Ids{kNotes}, kBob), Refusal::HomeFolder);
    EXPECT_EQ(run(&Rules::throw_away, Ids{list}), std::nullopt);
    EXPECT_EQ(run(&Rules::give, Ids{list}, kBob), Refusal::InTrash);
}

TEST_F(GiftRulesTest, TakingGivesTheRightsThatWereLeft) {
    const auto list = note("List");
    EXPECT_EQ(run(&Rules::let_next_owner, Ids{list}, Rights{Right::GiveAway}), std::nullopt);
    EXPECT_EQ(run(&Rules::give, Ids{list}, kBob), std::nullopt);
    auto gift = *last_.given;
    EXPECT_EQ(run(&Rules::take, gift), std::nullopt);
    const auto& taken = last_.entries.put.front();
    EXPECT_EQ(taken.folder, kNotes);
    EXPECT_EQ(taken.name, "List 2") << "there is one already";
    EXPECT_EQ(taken.allowed, Rights{Right::GiveAway});
    EXPECT_EQ(taken.maker, kAnn);

    gift.is_back = true;
    EXPECT_EQ(run(&Rules::take, gift), std::nullopt);
    EXPECT_EQ(last_.entries.put.front().allowed, Rights::all()) << "it was the giver's own";
}

TEST_F(GiftRulesTest, NothingIsTakenWithoutRoom) {
    const auto list = note("List");
    EXPECT_EQ(run(&Rules::give, Ids{list}, kBob), std::nullopt);
    const auto gift = *last_.given;
    limits_.most_entries = 1;
    EXPECT_EQ(run(&Rules::take, gift), Refusal::TooMany);
}

/// Ann and Bob, and the office between them.
class GiftOfficeTest : public testing::Test {
protected:
    void settle() {
        for (int i = 0; i < 4; ++i) {
            ASSERT_TRUE(office_->finish(10s));
            static_cast<void>(office_->settle());
        }
    }
    void open(PersonId owner) {
        office_->open(owner);
        settle();
    }
    template <typename... Wanted, typename... Given>
    std::optional<Refusal> run(PersonId owner, Rules::Result (Rules::*rule)(Wanted...) const,
                               const Given&... given) {
        const auto ticket = office_->run(owner, kNow, rule, given...);
        settle();
        return ticket ? std::nullopt : std::optional{ticket.refusal()};
    }
    EntryId note(PersonId owner) {
        EXPECT_EQ(run(owner, &Rules::keep, EntryId{5}, EntryKind::Note, "List", text("Milk")),
                  std::nullopt);
        return *office_->find(owner)->tree().children_of(EntryId{5}).rbegin();
    }
    const std::vector<Gift>& gifts(PersonId owner) { return office_->find(owner)->gifts(); }
    std::size_t count(PersonId owner) { return office_->find(owner)->tree().size(); }

    std::shared_ptr<MemoryInventoryStore> store_ = std::make_shared<MemoryInventoryStore>();
    std::optional<InventoryOffice<MemoryInventoryStore>> office_{std::in_place, store_};
};

TEST_F(GiftOfficeTest, AGiftReachesSomeoneWhoIsHere) {
    open(kAnn);
    open(kBob);
    EXPECT_EQ(run(kAnn, &Rules::give, Ids{note(kAnn)}, kBob), std::nullopt);
    ASSERT_EQ(gifts(kBob).size(), 1U);
    EXPECT_EQ(run(kBob, &Rules::take, Gift{gifts(kBob).front()}), std::nullopt);
    EXPECT_TRUE(gifts(kBob).empty());
    EXPECT_EQ(count(kBob), 1U);
    EXPECT_EQ(count(kAnn), 1U);
    EXPECT_EQ(store_->load(kBob)->gifts.size(), 0U);
}

TEST_F(GiftOfficeTest, AGiftWaitsForSomeoneWhoIsAway) {
    open(kAnn);
    EXPECT_EQ(run(kAnn, &Rules::give, Ids{note(kAnn)}, kBob), std::nullopt);
    office_.emplace(store_);
    open(kBob);
    EXPECT_EQ(gifts(kBob).size(), 1U);
}

TEST_F(GiftOfficeTest, WhatNobodyWantsGoesBack) {
    open(kAnn);
    const auto list = note(kAnn);
    const auto before = *office_->find(kAnn)->tree().find(list);
    // As if Ann had it from someone who forbade copies.
    InventoryChange change{.owner = kAnn,
                           .before = office_->find(kAnn)->stamp(),
                           .after = {.version = 2, .mark = 77},
                           .last_id = 100};
    change.edits.entries.put.push_back(before);
    change.edits.entries.put.front().allowed = Right::GiveAway;
    change.edits.entries.put.front().next_owner = Right::GiveAway;
    ASSERT_EQ(store_->save(change), land::Saving::Saved);
    office_.emplace(store_);
    open(kAnn);
    open(kBob);

    EXPECT_EQ(run(kAnn, &Rules::give, Ids{list}, kBob), std::nullopt);
    EXPECT_EQ(count(kAnn), 0U);
    EXPECT_EQ(run(kBob, &Rules::refuse, Gift{gifts(kBob).front()}), std::nullopt);
    EXPECT_EQ(count(kBob), 0U);
    EXPECT_EQ(count(kAnn), 1U) << "without asking Ann";
    EXPECT_EQ(store_->load(kAnn)->entries.size(), 1U);
    EXPECT_TRUE(store_->load(kAnn)->gifts.empty());
    EXPECT_EQ(store_->content_count(), 1U);
}

TEST_F(GiftOfficeTest, ACopyThatNobodyWantsIsForgotten) {
    open(kAnn);
    open(kBob);
    const auto list = note(kAnn);
    EXPECT_EQ(run(kAnn, &Rules::give, Ids{list}, kBob), std::nullopt);
    EXPECT_EQ(run(kAnn, &Rules::throw_away, Ids{list}), std::nullopt);
    EXPECT_EQ(run(kAnn, &Rules::empty_trash), std::nullopt);
    EXPECT_EQ(store_->content_count(), 1U) << "the gift still needs it";
    EXPECT_EQ(run(kBob, &Rules::refuse, Gift{gifts(kBob).front()}), std::nullopt);
    EXPECT_EQ(store_->content_count(), 0U);
}

TEST_F(GiftOfficeTest, NobodyIsBuriedInGifts) {
    open(kAnn);
    const auto list = note(kAnn);
    for (std::size_t i = 0; i <= MemoryInventoryStore::kMostGifts; ++i) {
        static_cast<void>(run(kAnn, &Rules::give, Ids{list}, kBob));
    }
    EXPECT_EQ(store_->load(kBob)->gifts.size(), MemoryInventoryStore::kMostGifts);
    EXPECT_EQ(count(kAnn), 1U);
}

}  // namespace
}  // namespace vw::inventory
