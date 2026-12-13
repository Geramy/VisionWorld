#include "../Support/InventoryFixture.hpp"

#include <chrono>

namespace vw::inventory {
namespace {

using Ids = std::vector<EntryId>;

class EntryTreeTest : public InventoryFixture {};

TEST_F(EntryTreeTest, EveryoneHasTheFirstFolders) {
    EXPECT_EQ(tree_.size(), 0U);
    for (const auto& home : HomeFolders::kAll) {
        EXPECT_TRUE(tree_.is_folder(home.id));
        EXPECT_EQ(tree_.name_of(home.id), home.name);
        EXPECT_EQ(tree_.path_to(home.id), Ids{home.id});
        EXPECT_LT(static_cast<std::uint64_t>(home.id), HomeFolders::kFirstOwnId);
    }
    EXPECT_TRUE(tree_.is_folder(kTop));
    EXPECT_FALSE(tree_.is_folder(EntryId{77}));
    EXPECT_EQ(HomeFolders::for_kind(EntryKind::Note), kNotes);
    EXPECT_EQ(HomeFolders::for_kind(EntryKind::Folder), kTop);
}

TEST_F(EntryTreeTest, KnowsWhatLiesWhere) {
    const auto house = folder("House");
    const auto room = folder("Room", house);
    const auto list = note("List", room);
    EXPECT_EQ(way_to(list), "House/Room/List");
    EXPECT_TRUE(tree_.is_within(list, house));
    EXPECT_TRUE(tree_.is_within(list, kTop));
    EXPECT_FALSE(tree_.is_within(house, room));
    EXPECT_EQ(tree_.all_within(house), (Ids{house, room, list}));
    EXPECT_EQ(tree_.height_of(house), 2U);
    EXPECT_EQ(tree_.height_of(list), 0U);

    tree_.apply({.put = {}, .gone = {list}});
    EXPECT_TRUE(tree_.children_of(room).empty());
    EXPECT_EQ(tree_.size(), 2U);
}

TEST_F(EntryTreeTest, TenThousandItemsStayQuick) {
    limits_.most_entries = 20'002;
    const auto start = std::chrono::steady_clock::now();
    const auto store = folder("Store");
    for (int i = 0; i < 10'000; ++i) {
        note("Note " + std::to_string(i), store);
    }
    ASSERT_EQ(run(&InventoryRules::copy, Ids{store}, kNotes), std::nullopt) << "10,001 at once";
    EXPECT_EQ(tree_.size(), 20'002U);
    EXPECT_EQ(run(&InventoryRules::copy, Ids{store}, kNotes), land::Refusal::TooMany);
    EXPECT_LT(std::chrono::steady_clock::now() - start, std::chrono::seconds{20});
}

}  // namespace
}  // namespace vw::inventory
