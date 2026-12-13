#include <VWClientCore/Inventory/EntryOrder.hpp>

#include <gtest/gtest.h>

#include <chrono>

namespace vw::client {
namespace {

using namespace inventory;

ShownEntry one(const std::string& name, EntryKind kind, int changed) {
    return {.entry = {.id = EntryId{100},
                      .kind = kind,
                      .name = name,
                      .changed_at = land::Time{std::chrono::seconds{changed}}},
            .maker = {},
            .lies_in = {}};
}

std::vector<std::string> sorted(EntryOrder::By by) {
    std::vector entries{one("Note 10", EntryKind::Note, 5), one("note 9", EntryKind::Note, 1),
                        one("Beach", EntryKind::Place, 3), one("Zoo", EntryKind::Folder, 2)};
    EntryOrder::sort(entries, by);
    std::vector<std::string> names;
    for (const auto& entry : entries) {
        names.push_back(entry.entry.name);
    }
    return names;
}

TEST(EntryOrderTest, SortsAsPeopleDo) {
    using Names = std::vector<std::string>;
    EXPECT_EQ(sorted(EntryOrder::By::Name), (Names{"Zoo", "Beach", "note 9", "Note 10"}));
    EXPECT_EQ(sorted(EntryOrder::By::Newest), (Names{"Zoo", "Note 10", "Beach", "note 9"}));
    EXPECT_EQ(sorted(EntryOrder::By::Kind), (Names{"Zoo", "note 9", "Note 10", "Beach"}));
}

TEST(EntryOrderTest, NumbersCountByTheirValue) {
    EXPECT_TRUE(EntryOrder::is_before("Chair 2", "chair 10"));
    EXPECT_TRUE(EntryOrder::is_before("Chair 002", "Chair 10"));
    EXPECT_FALSE(EntryOrder::is_before("Chair 10", "Chair 2"));
    EXPECT_TRUE(EntryOrder::is_before("Chair", "Chair 2"));
    EXPECT_FALSE(EntryOrder::is_before("Same", "Same"));
}

}  // namespace
}  // namespace vw::client
