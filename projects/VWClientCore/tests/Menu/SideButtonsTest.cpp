#include <VWClientCore/Menu/PageCounts.hpp>

#include <gtest/gtest.h>

#include <string_view>
#include <vector>

namespace vw::client {
namespace {

std::vector<std::string_view> names(const std::vector<std::string>& pages) {
    std::vector<std::string_view> names;
    for (const auto& shown : SideButtons::with(pages)) {
        names.push_back(SideButtons::kAll[shown.number].name);
    }
    return names;
}

TEST(SideButtonsTest, OnlyWhatHasAPageHasAButton) {
    EXPECT_EQ(names({}), (std::vector<std::string_view>{"menu"}));
    EXPECT_EQ(names({"people", "settings"}), (std::vector<std::string_view>{"menu", "friends"}));
    EXPECT_EQ(names({"inventory", "chat", "friends"}),
              (std::vector<std::string_view>{"menu", "friends", "chat", "inventory"}));
}

TEST(SideButtonsTest, FriendsOpenWhoIsNearbyUntilTheyHaveAPage) {
    EXPECT_EQ(SideButtons::with({"people"})[1].page, "people");
    EXPECT_EQ(SideButtons::with({"people", "friends"})[1].page, "friends");
}

TEST(SideButtonsTest, BuildWaitsForItsPage) {
    EXPECT_EQ(names({"build"}), (std::vector<std::string_view>{"menu", "build"}));
}

TEST(SideButtonsTest, TheBarHasMoreThanTheRowOfAScreen) {
    std::vector<std::string_view> names;
    for (const auto& shown : SideButtons::with({"friends", "chat", "avatar", "inventory", "settings"},
                                               SideButtons::Form::Bar)) {
        names.push_back(SideButtons::kAll[shown.number].title);
    }
    EXPECT_EQ(names, (std::vector<std::string_view>{"", "Friends", "Chat", "Avatar", "Inventory", "Map",
                                                    "Settings", "More"}));
    EXPECT_EQ(SideButtons::kInRow, 6U);
}

TEST(PageCountsTest, KeepsANumberForEachPageWithAButton) {
    PageCounts counts;
    counts.set("chat", 3);
    counts.set("rename", 7);
    EXPECT_EQ(counts.of("chat"), 3U);
    EXPECT_EQ(counts.of("friends"), 0U);
    EXPECT_EQ(counts.of("rename"), 0U);
    counts.set("chat", 0);
    EXPECT_EQ(counts.of("chat"), 0U);
}

}  // namespace
}  // namespace vw::client
