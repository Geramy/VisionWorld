#include "../Support/InventoryFixture.hpp"

namespace vw::inventory {
namespace {

using land::Refusal;
using Ids = std::vector<EntryId>;
using Rules = InventoryRules;

class TrashRulesTest : public InventoryFixture {};

TEST_F(TrashRulesTest, ThrownAwayThingsCanComeBack) {
    const auto house = folder("House");
    const auto list = note("List", house);
    const auto other = note("Other");
    ASSERT_EQ(run(&Rules::throw_away, Ids{house, other}), std::nullopt);
    EXPECT_EQ(way_to(list), "Trash/House/List");
    EXPECT_TRUE(tree_.is_in_trash(list));
    ASSERT_EQ(run(&Rules::restore, Ids{house, other}), std::nullopt);
    EXPECT_EQ(way_to(list), "House/List");
    EXPECT_EQ(way_to(other), "Notes/Other");
    EXPECT_EQ(at(house).thrown_from, std::nullopt);
}

TEST_F(TrashRulesTest, WithoutTheirOldFolderTheyGoWhereTheyBelong) {
    const auto house = folder("House");
    const auto list = note("List", house);
    const auto room = folder("Room", house);
    ASSERT_EQ(run(&Rules::throw_away, Ids{list, room}), std::nullopt);
    ASSERT_EQ(run(&Rules::throw_away, Ids{house}), std::nullopt);
    ASSERT_EQ(run(&Rules::restore, Ids{list, room}), std::nullopt);
    EXPECT_EQ(way_to(list), "Notes/List");
    EXPECT_EQ(way_to(room), "Room");
}

TEST_F(TrashRulesTest, SomethingInsideAThrownFolderComesBackAlone) {
    const auto house = folder("House");
    const auto list = note("List", house);
    ASSERT_EQ(run(&Rules::throw_away, Ids{house}), std::nullopt);
    ASSERT_EQ(run(&Rules::restore, Ids{list}), std::nullopt);
    EXPECT_EQ(way_to(list), "Notes/List");
    EXPECT_EQ(way_to(house), "Trash/House");
}

TEST_F(TrashRulesTest, MovingIntoAndOutOfTheTrashIsTheSame) {
    const auto list = note("List");
    ASSERT_EQ(run(&Rules::move, Ids{list}, kTrash), std::nullopt);
    EXPECT_EQ(at(list).thrown_from, kNotes);
    ASSERT_EQ(run(&Rules::move, Ids{list}, kTop), std::nullopt);
    EXPECT_EQ(at(list).thrown_from, std::nullopt);
    EXPECT_EQ(way_to(list), "List");
}

TEST_F(TrashRulesTest, NothingNewGoesIntoTheTrash) {
    const auto house = folder("House");
    const auto list = note("List", house);
    const auto other = note("Other");
    ASSERT_EQ(run(&Rules::throw_away, Ids{house}), std::nullopt);
    for (const auto to : {kTrash, house}) {
        EXPECT_EQ(run(&Rules::make_folder, to, "New"), Refusal::InTrash);
        EXPECT_EQ(run(&Rules::copy, Ids{other}, to), Refusal::InTrash);
    }
    EXPECT_EQ(run(&Rules::move, Ids{other}, house), Refusal::InTrash);
    EXPECT_EQ(run(&Rules::write, list, text("x")), Refusal::InTrash);
    EXPECT_EQ(run(&Rules::throw_away, Ids{list}), Refusal::InTrash);
}

TEST_F(TrashRulesTest, OnlyTheTrashForgetsForGood) {
    const auto house = folder("House");
    const auto list = note("List", house);
    const auto keep = note("Keep");
    EXPECT_EQ(run(&Rules::remove, Ids{list}), Refusal::NoSuchEntry) << "not thrown away yet";
    EXPECT_EQ(run(&Rules::restore, Ids{list}), Refusal::NoSuchEntry);
    ASSERT_EQ(run(&Rules::throw_away, Ids{house}), std::nullopt);
    ASSERT_EQ(run(&Rules::remove, Ids{list}), std::nullopt);
    EXPECT_EQ(tree_.find(list), nullptr);

    note("Another");
    ASSERT_EQ(run(&Rules::empty_trash), std::nullopt);
    EXPECT_EQ(tree_.size(), 2U);
    EXPECT_NE(tree_.find(keep), nullptr);
    EXPECT_EQ(run(&Rules::empty_trash), std::nullopt) << "an empty one stays empty";
}

}  // namespace
}  // namespace vw::inventory
