#include <VWClientCore/Inventory/InventoryWords.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(InventoryWordsTest, HasASentenceForEveryRefusal) {
    for (int number = 0; number <= static_cast<int>(land::Refusal::BadContent); ++number) {
        EXPECT_TRUE(InventoryWords::about(static_cast<land::Refusal>(number)).ends_with('.'));
    }
}

TEST(InventoryWordsTest, SaysNothingWhenItWorked) {
    EXPECT_EQ(InventoryWords::about(InventoryOutcome{}), "");
    EXPECT_FALSE(InventoryWords::about(InventoryOutcome{.is_lost = true}).empty());
}

}  // namespace
}  // namespace vw::client
