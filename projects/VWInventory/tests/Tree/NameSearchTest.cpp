#include "../Support/InventoryFixture.hpp"

#include <VWInventory/Tree/NameSearch.hpp>

namespace vw::inventory {
namespace {

using Ids = std::vector<EntryId>;

class NameSearchTest : public InventoryFixture {};

TEST_F(NameSearchTest, FindsPartsOfNamesEverywhere) {
    const auto garden = folder("Garden");
    const auto chair = note("Garden chair", garden);
    const auto old = note("My old GARDEN");
    now_ += std::chrono::seconds{5};
    const auto newer = note("Gardener");
    EXPECT_EQ(NameSearch::find(tree_, "garden", 10), (Ids{newer, chair, garden, old}))
        << "beginnings first, then the newest";
    EXPECT_EQ(NameSearch::find(tree_, "GARD", 1), Ids{newer});
    EXPECT_TRUE(NameSearch::find(tree_, "house", 10).empty());
    EXPECT_TRUE(NameSearch::find(tree_, "", 10).empty());
}

TEST_F(NameSearchTest, LeavesOutTheTrash) {
    const auto box = folder("Box");
    note("Letter", box);
    ASSERT_EQ(run(&InventoryRules::throw_away, Ids{box}), std::nullopt);
    EXPECT_TRUE(NameSearch::find(tree_, "letter", 10).empty());
}

}  // namespace
}  // namespace vw::inventory
