#include <VWClientCore/Ownership/AreaOutline.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>

namespace vw::client {
namespace {

constexpr auto kCity = static_cast<AreaId>(1);
constexpr auto kParcel = static_cast<AreaId>(2);

land::CityPlan city() {
    land::CityPlan plan;
    plan.areas = {{.id = kCity, .owner = {}}, {.id = kParcel, .owner = {}}};
    plan.tiles.assign(land::Tile::kPerCity, 0);
    return plan;
}

void give(land::CityPlan& plan, std::int32_t x, std::int32_t z) {
    plan.tiles[land::Tile{.x = x, .z = z}.index()] = 1;
}

std::int32_t length(const std::vector<AreaOutline::Line>& lines) {
    std::int32_t metres = 0;
    for (const auto& line : lines) {
        metres += std::abs(line.to.x - line.from.x) + std::abs(line.to.z - line.from.z);
    }
    return metres;
}

TEST(AreaOutlineTest, AWholeCityIsASquare) {
    const auto lines = AreaOutline::of({}, {});
    EXPECT_EQ(lines.size(), 4U);
    EXPECT_EQ(length(lines), 4 * 1024);
    land::CityPlan one;
    one.areas = {{.id = kCity, .owner = {}}};
    EXPECT_EQ(AreaOutline::of(one, kCity), lines);
}

TEST(AreaOutlineTest, APieceOfTilesHasOneLineForEachSide) {
    auto plan = city();
    for (const auto x : {4, 5, 6}) {
        for (const auto z : {10, 11}) {
            give(plan, x, z);
        }
    }
    const auto lines = AreaOutline::of(plan, kParcel);
    EXPECT_EQ(lines.size(), 4U);
    EXPECT_EQ(length(lines), 2 * (48 + 32));
    const AreaOutline::Line north{{64, 160}, {112, 160}};
    EXPECT_NE(std::ranges::find(lines, north), lines.end());
    EXPECT_EQ(length(AreaOutline::of(plan, kCity)), 4 * 1024 + 2 * (48 + 32)) << "around the hole too";
}

TEST(AreaOutlineTest, AnLHasSixSides) {
    auto plan = city();
    give(plan, 0, 0);
    give(plan, 0, 1);
    give(plan, 1, 1);
    EXPECT_EQ(AreaOutline::of(plan, kParcel).size(), 6U);
}

TEST(AreaOutlineTest, UnknownLandHasNone) {
    EXPECT_TRUE(AreaOutline::of(city(), static_cast<AreaId>(9)).empty());
    EXPECT_TRUE(AreaOutline::of({}, kCity).empty());
}

}  // namespace
}  // namespace vw::client
