#include <VWClientCore/Map/MapSheet.hpp>

#include <VWClientCore/Map/MapLook.hpp>

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::client {
namespace {

constexpr float kFrame = 1.0F / 90.0F;
constexpr float kReach = MapLook::kReachMetres;

TEST(MapSheetTest, IsDrawnOnceForSomeoneWhoStandsStill) {
    MapSheet sheet;
    int count = 0;
    for (int i = 0; i < 1000; ++i) {
        count += sheet.update({3.3F, -8.1F}, kReach, false, kFrame) ? 1 : 0;
    }
    EXPECT_EQ(count, 1);
}

TEST(MapSheetTest, AlwaysCoversTheMapOfARunnerAndIsSeldomDrawn) {
    MapSheet sheet;
    int count = 0;
    constexpr int kSeconds = 600;
    for (int i = 0; i < kSeconds * 90; ++i) {
        const auto run = 5.0F * kFrame * static_cast<float>(i);
        const MapLens::Place runner{-900.0F + run, 400.0F - run / 2};
        count += sheet.update(runner, kReach, false, kFrame) ? 1 : 0;
        const auto low = sheet.on_sheet({runner.x - kReach, runner.z - kReach});
        const auto high = sheet.on_sheet({runner.x + kReach, runner.z + kReach});
        EXPECT_GT(std::min(low.x, low.z), 0.0F);
        EXPECT_LT(std::max(high.x, high.z), 1.0F);
    }
    EXPECT_LE(count, 3 * kSeconds / 60 + 5);
}

TEST(MapSheetTest, WaitsWhileLandKeepsArriving) {
    MapSheet sheet;
    int count = 0;
    for (int i = 0; i < 90 * 4; ++i) {
        count += sheet.update({0, 0}, kReach, true, kFrame) ? 1 : 0;
    }
    EXPECT_GE(count, 7);
    EXPECT_LE(count, 9);
}

TEST(MapSheetTest, ShowsTheLastPieceOfLandThatArrived) {
    MapSheet sheet;
    ASSERT_TRUE(sheet.update({0, 0}, kReach, true, kFrame));
    ASSERT_FALSE(sheet.update({0, 0}, kReach, true, kFrame));
    bool was_drawn = false;
    for (int i = 0; i < 90; ++i) {
        was_drawn = sheet.update({0, 0}, kReach, false, kFrame) || was_drawn;
    }
    EXPECT_TRUE(was_drawn);
}

TEST(MapSheetTest, PutsEachPlaceOnTheSamePixelsOfEverySheet) {
    MapSheet sheet;
    const auto part_of_pixel = [&] {
        const auto pixels = sheet.on_sheet({-0.25F, 7.5F}).x * MapSheet::kPixelsPerSide;
        return pixels - static_cast<float>(static_cast<int>(pixels));
    };
    ASSERT_TRUE(sheet.update({-12.34F, 5.6F}, kReach, false, kFrame));
    const auto before = part_of_pixel();
    ASSERT_TRUE(sheet.update({-200.77F, 5.6F}, kReach, false, kFrame));
    EXPECT_FLOAT_EQ(part_of_pixel(), before);
}

}  // namespace
}  // namespace vw::client
