#include "../Support/InventoryFixture.hpp"

namespace vw::inventory {
namespace {

using land::Refusal;
using Ids = std::vector<EntryId>;
using Rules = InventoryRules;

class RightsTest : public InventoryFixture {};

TEST_F(RightsTest, NobodyCanPassOnMoreThanTheyHold) {
    for (std::uint8_t held = 0; held <= Rights::all().bits(); ++held) {
        const auto allowed = Rights::from_bits(held);
        const auto id = gift("Gift", allowed);
        for (std::uint8_t wanted = 0; wanted <= Rights::all().bits(); ++wanted) {
            const auto next = Rights::from_bits(wanted);
            const auto before = at(id).next_owner;
            const auto refusal = run(&Rules::let_next_owner, Ids{id}, next);
            EXPECT_EQ(refusal.has_value(), !allowed.include(next));
            EXPECT_EQ(at(id).next_owner, refusal ? before : next);
            EXPECT_TRUE(at(id).allowed.include(at(id).next_owner));
            EXPECT_EQ(at(id).allowed, allowed);
        }
    }
}

TEST_F(RightsTest, AFolderPassesThemOnAsFarAsTheyGo) {
    const auto box = folder("Box");
    const auto mine = note("Mine", box);
    const auto gift_id = gift("Gift", Right::GiveAway, box);
    ASSERT_EQ(run(&Rules::let_next_owner, Ids{box}, Rights{Right::Copy} | Right::GiveAway),
              std::nullopt);
    EXPECT_EQ(at(mine).next_owner, Rights{Right::Copy} | Right::GiveAway);
    EXPECT_EQ(at(gift_id).next_owner, Rights{Right::GiveAway});
}

TEST_F(RightsTest, WhatMayNotBeChangedStaysAsItIs) {
    auto entry = at(note("Letter"));
    entry.allowed = Right::Copy;
    tree_.apply({.put = {entry}, .gone = {}});
    EXPECT_EQ(run(&Rules::write, entry.id, text("New")), Refusal::RightNotHeld);
    EXPECT_EQ(run(&Rules::rename, entry.id, "My own name for it"), std::nullopt);
    ASSERT_EQ(run(&Rules::copy, Ids{entry.id}, kNotes), std::nullopt);
    EXPECT_EQ(last_.entries.put.front().allowed, Rights{Right::Copy}) << "a copy is no way out";
}

TEST(RightsSetTest, KnowsNoOtherBits) {
    EXPECT_EQ(Rights::from_bits(0xFF), Rights::all());
    EXPECT_TRUE(Rights::all().include(Right::Change));
    EXPECT_FALSE((Rights{Right::Copy} | Right::GiveAway).include(Right::Change));
}

}  // namespace
}  // namespace vw::inventory
