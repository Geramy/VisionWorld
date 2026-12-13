#include "../Support/InventoryFixture.hpp"

#include <VWInventory/Rules/FreeNames.hpp>

namespace vw::inventory {
namespace {

using land::Refusal;
using Ids = std::vector<EntryId>;
using Rules = InventoryRules;

class CopyRulesTest : public InventoryFixture {
protected:
    [[nodiscard]] std::vector<std::string> names_in(EntryId folder) const {
        std::vector<std::string> names;
        for (const auto id : tree_.children_of(folder)) {
            names.push_back(tree_.name_of(id));
        }
        return names;
    }
};

TEST_F(CopyRulesTest, CopiesAFolderWithAllInIt) {
    const auto house = folder("House");
    const auto room = folder("Room", house);
    const auto list = note("List", room);
    ASSERT_EQ(run(&Rules::copy, Ids{house}, EntryId{1}), std::nullopt);
    EXPECT_TRUE(last_.contents.empty()) << "the same content does not cost anything again";
    ASSERT_EQ(last_.entries.put.size(), 3U);
    const auto& copy = last_.entries.put.back();
    EXPECT_EQ(way_to(copy.id), "Things/House/Room/List");
    EXPECT_EQ(copy.content, at(list).content);
    EXPECT_NE(copy.id, list);
    EXPECT_EQ(way_to(list), "House/Room/List");
}

TEST_F(CopyRulesTest, GivesCopiesNamesOfTheirOwn) {
    const auto chair = note("Chair");
    for (int i = 0; i < 2; ++i) {
        ASSERT_EQ(run(&Rules::copy, Ids{chair}, kNotes), std::nullopt);
    }
    ASSERT_EQ(run(&Rules::copy, Ids{last_.entries.put.front().id}, kNotes), std::nullopt);
    EXPECT_EQ(names_in(kNotes), (std::vector<std::string>{"Chair", "Chair 2", "Chair 3", "Chair 4"}));
}

TEST_F(CopyRulesTest, ALongNameMakesRoomForTheNumber) {
    const std::string longest = std::string(63, 'a') + "b";
    const auto id = note(longest);
    ASSERT_EQ(run(&Rules::copy, Ids{id}, kNotes), std::nullopt);
    EXPECT_EQ(last_.entries.put.front().name, std::string(62, 'a') + " 2");
    FreeNames names{tree_, kNotes};
    EXPECT_EQ(names.take("7"), "7");
    EXPECT_EQ(names.take("7"), "7 2");
}

TEST_F(CopyRulesTest, WhatMayNotBeCopiedStopsTheWholeCopy) {
    const auto box = folder("Box");
    note("Mine", box);
    const auto statue = gift("Statue", Right::GiveAway, box);
    EXPECT_EQ(run(&Rules::copy, Ids{statue}, kTop), Refusal::RightNotHeld);
    EXPECT_EQ(run(&Rules::copy, Ids{box}, kTop), Refusal::RightNotHeld);
    EXPECT_EQ(tree_.size(), 3U);
    EXPECT_EQ(run(&Rules::move, Ids{box}, EntryId{1}), std::nullopt) << "but it can be moved";
}

}  // namespace
}  // namespace vw::inventory
