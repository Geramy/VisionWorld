#include <VWClientCore/Options/OptionSheet.hpp>

#include <gtest/gtest.h>

#include <set>

namespace vw::client {
namespace {

std::vector<Option> options(std::size_t count) {
    std::vector<Option> options(count);
    for (std::size_t i = 0; i < count; ++i) {
        options[i].id = std::to_string(i);
    }
    return options;
}

TEST(OptionSheetTest, ShowsAShortListAtOnce) {
    for (const std::size_t count : {0U, 1U, 6U}) {
        const auto list = options(count);
        const OptionSheet sheet{list};
        EXPECT_EQ(sheet.shown().size(), count);
        EXPECT_FALSE(sheet.has_more() || sheet.has_earlier());
    }
}

TEST(OptionSheetTest, ShowsEveryOptionOfALongListOnce) {
    for (std::size_t count = 7; count < 30; ++count) {
        const auto list = options(count);
        OptionSheet sheet{list};
        std::set<std::string> seen;
        for (bool is_done = false; !is_done; sheet.show_more()) {
            EXPECT_LE(sheet.shown().size() + (sheet.has_more() ? 1 : 0), OptionSheet::kMostRows);
            for (const auto& option : sheet.shown()) {
                EXPECT_TRUE(seen.insert(option.id).second) << "shown twice: " << option.id;
            }
            is_done = !sheet.has_more();
        }
        EXPECT_EQ(seen.size(), count);
    }
}

TEST(OptionSheetTest, KnowsTheLandOfOneRowAndOfAll) {
    auto list = options(3);
    list[0].piece = land::TileSet::rectangle({.x = 0, .z = 0}, 2, 2);
    list[2].piece = land::TileSet::rectangle({.x = 0, .z = 0}, 4, 4);
    const OptionSheet sheet{list};
    EXPECT_EQ(sheet.pieces({}), (std::vector{list[0].piece, list[2].piece}));
    EXPECT_EQ(sheet.pieces(2), std::vector{list[2].piece});
    EXPECT_TRUE(sheet.pieces(1).empty());
    EXPECT_EQ(sheet.pieces(OptionSheet::kMostRows).size(), 2U) << "More";
}

TEST(OptionSheetTest, GoesBack) {
    const auto list = options(14);
    OptionSheet sheet{list};
    sheet.show_more();
    sheet.show_more();
    sheet.show_more();
    EXPECT_EQ(sheet.shown().front().id, "10");
    sheet.show_earlier();
    EXPECT_EQ(sheet.shown().front().id, "5");
    sheet.show_earlier();
    sheet.show_earlier();
    EXPECT_EQ(sheet.shown().front().id, "0");
    EXPECT_FALSE(sheet.has_earlier());
}

}  // namespace
}  // namespace vw::client
