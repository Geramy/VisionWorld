#include <VWClientCore/Menu/PageCounts.hpp>

#include <VWClientCore/Hud/HudBoard.hpp>

#include <gtest/gtest.h>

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

TEST(SideButtonsTest, AllOfThemFitAtEachSideOfTheView) {
    for (const auto point : {HudPoint::Left, HudPoint::Right}) {
        HudBoard board;
        for (const auto& button : SideButtons::kAll) {
            board.put({.name = std::string{button.name},
                       .point = point,
                       .half_width_metres = SideButtons::kRadiusMetres,
                       .half_height_metres = SideButtons::kRadiusMetres});
        }
        for (const auto& button : SideButtons::kAll) {
            EXPECT_TRUE(board.place_of(button.name)) << button.name;
        }
        EXPECT_GT(board.place_of("menu")->pitch, board.place_of("inventory")->pitch);
    }
}

TEST(PageCountsTest, KeepsANumberForEachPageWithAButton) {
    PageCounts counts;
    counts.set("chat", 3);
    counts.set("settings", 7);
    EXPECT_EQ(counts.of("chat"), 3U);
    EXPECT_EQ(counts.of("friends"), 0U);
    EXPECT_EQ(counts.of("settings"), 0U);
    counts.set("chat", 0);
    EXPECT_EQ(counts.of("chat"), 0U);
}

}  // namespace
}  // namespace vw::client
