#include <VWBot/Town/TownPlan.hpp>
#include <VWLand/Things/ThingLimits.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <tuple>
#include <utility>

namespace vw::bot {
namespace {

/// Level, gently rolling, a hillside, and more.
const std::vector<TownGround::Land> kLands{
    [](float, float) { return 3.0F; },
    [](float x, float z) { return 3.0F + std::sin(x / 40.0F) + std::cos(z / 55.0F); },
    [](float x, float z) { return 20.0F + x * 0.06F - z * 0.03F; },
    // As it is where the first one stands, between 1.6 and 4.5 m above the sea.
    [](float x, float z) { return 2.9F + 0.9F * std::cos(x / 75.0F) - 0.7F * std::cos((z - 400.0F) / 40.0F + x / 300.0F); },
};

TEST(TownPlan, KeepsToTheLimitsOfEverybody) {
    for (const auto& land : kLands) {
        std::map<std::pair<int, int>, std::pair<std::uint32_t, std::uint32_t>> cells;
        for (const auto& piece : TownPlan::make(land)) {
            ASSERT_TRUE(piece.form.is_valid());
            ASSERT_TRUE(piece.pose.is_valid());
            const auto place = piece.pose.place.metres();
            auto& [things, triangles] = cells[{static_cast<int>(place.x / 32.0F), static_cast<int>(place.z / 32.0F)}];
            ++things;
            triangles += piece.form.triangles();
        }
        for (const auto& [cell, held] : cells) {
            EXPECT_LE(held.first, land::ThingLimits{}.things) << cell.first << " " << cell.second;
            EXPECT_LE(held.second, land::ThingLimits{}.triangles) << cell.first << " " << cell.second;
        }
    }
}

TEST(TownPlan, IsATownAndStaysOnItsGround) {
    const auto pieces = TownPlan::make(kLands[1]);
    EXPECT_GT(pieces.size(), 1'500U);
    EXPECT_LT(pieces.size(), 5'000U);
    for (const auto& piece : pieces) {
        const auto place = piece.pose.place.metres();
        EXPECT_TRUE(TownPlan::kGround.holds(place.x, place.z)) << place.x << " " << place.z;
    }
}

TEST(TownPlan, IsTheSameEachTimeAndHoldsNothingTwice) {
    const auto pieces = TownPlan::make(kLands[1]);
    const auto again = TownPlan::make(kLands[1]);
    ASSERT_EQ(pieces.size(), again.size());
    std::set<std::tuple<int, int, int, std::uint32_t, int>> seen;
    for (std::size_t i = 0; i < pieces.size(); ++i) {
        ASSERT_EQ(pieces[i].form, again[i].form);
        ASSERT_EQ(pieces[i].pose, again[i].pose);
        const auto& place = pieces[i].pose.place;
        EXPECT_TRUE(seen.emplace(place.x, place.y, place.z, pieces[i].form.color, pieces[i].form.size.x).second);
    }
}

}  // namespace
}  // namespace vw::bot
