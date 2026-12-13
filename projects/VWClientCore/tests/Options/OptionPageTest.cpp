#include <VWClientCore/Options/OptionPage.hpp>

#include <VWClientCore/Options/OptionSheet.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace vw::client {
namespace {

std::vector<Option> options(int count) {
    return std::vector<Option>(static_cast<std::size_t>(count), {.name = "Wave", .symbol = "hand"});
}

TEST(OptionPageTest, SaysWhatTheOptionsAreFor) {
    const auto one = options(1);
    const OptionSheet sheet{one};
    EXPECT_EQ(page_of({}, "", sheet, 1).title, "This place");
    EXPECT_EQ(page_of({.player = PlayerId{4}}, "", sheet, 1).title, "This person");
    EXPECT_EQ(page_of({.player = PlayerId{4}, .name = "Ada"}, "", sheet, 1).title, "Ada");
    EXPECT_EQ(page_of({}, "Split off a piece", sheet, 1).title, "Split off a piece");
    Target land;
    land.land.emplace();
    EXPECT_EQ(page_of(land, "", sheet, 1).title, land.land->title());
}

TEST(OptionPageTest, GivesNoDistanceToPeopleWhoWalk) {
    const std::vector<Option> nothing;
    const OptionSheet none{nothing};
    EXPECT_EQ(page_of({.metres_away = 9, .player = PlayerId{4}}, "", none, 1).metres_away, 0.0F);
    EXPECT_EQ(page_of({.metres_away = 9}, "", none, 1).metres_away, 9.0F);
}

TEST(OptionPageTest, HasARowForEachOptionAndOneForMore) {
    const auto two = options(2);
    EXPECT_EQ(page_of({}, "", OptionSheet{two}, 3).rows.size(), 2U);
    const auto nine = options(9);
    const auto page = page_of({}, "", OptionSheet{nine}, 3);
    EXPECT_EQ(page.rows.back().name, "More");
    EXPECT_EQ(page.number, 3U);
}

}  // namespace
}  // namespace vw::client
