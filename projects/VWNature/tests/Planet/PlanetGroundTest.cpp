#include "RealPlanetTest.hpp"

#include <VWNature/Planet/Catchment.hpp>
#include <VWNature/Planet/Channels.hpp>
#include <VWNature/Planet/LocalMap.hpp>
#include <VWNature/Planet/PlanetGround.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace vw::nature {
namespace {

class PlanetGroundTest : public RealPlanetTest {
protected:
    /// Beside the first place to start, where a great river comes to the sea.
    static constexpr double kNorth = 27.02;
    static constexpr double kEast = -39.95;
    /// On a great river, far from the sea: beside a mouth the bed lies below the sea.
    static constexpr struct {
        double north;
        double east;
    } kInland{24.4, -41.548};
};

TEST_F(PlanetGroundTest, IsTheSameOnEveryMachine) {
    const PlanetGround ground{plan_file()};
    EXPECT_EQ(digest(ground.heights(piece_at(kNorth, kEast, 8))), 0x8BBC'0EB7'02DF'0309U);
    EXPECT_EQ(digest(ground.heights(piece_at(kNorth, kEast, 14))), 0x2A70'0924'70E1'5496U);
    const auto water = ground.water(piece_at(kNorth, kEast, 8));
    ASSERT_NE(water, nullptr);
    std::uint64_t sum = 0;
    for (const auto level : water->levels()) {
        sum = sum * 31 + static_cast<std::uint32_t>(level);
    }
    EXPECT_EQ(sum, 0xBC42'1EDD'545A'F924U);
}

TEST_F(PlanetGroundTest, NeverWaitsUnlessAskedForAPiece) {
    const PlanetGround ground{plan_file()};
    const auto piece = piece_at(kNorth, kEast, 14);
    const auto direction = piece.direction_at({64.3, 64.9});
    EXPECT_FALSE(ground.known_height(direction).has_value());
    EXPECT_FALSE(ground.is_ready(piece, Need::Now));
    // From far above there is nothing to wait for.
    EXPECT_TRUE(ground.is_ready(piece_at(kNorth, kEast, 3), Need::Now));
    ground.finish();
    EXPECT_TRUE(ground.is_ready(piece, Need::Now));
    EXPECT_TRUE(ground.known_height(direction).has_value());
}

TEST_F(PlanetGroundTest, FeetStandOnTheFinestPiece) {
    const PlanetGround ground{plan_file()};
    const auto piece = piece_at(kNorth, kEast, globe::PieceId::kFinest);
    std::vector<std::int32_t> centimetres;
    for (const auto height : ground.heights(piece)) {
        centimetres.push_back(static_cast<std::int32_t>(std::lround(height * 100.0F)));
    }
    const TerrainChunk chunk{{}, 1, std::move(centimetres)};
    for (auto i = 0; i < 200; ++i) {
        const globe::PieceId::Spot spot{0.5 + 0.637 * i, 127.5 - 0.611 * i};
        const auto known = ground.known_height(piece.direction_at(spot));
        ASSERT_TRUE(known.has_value());
        EXPECT_NEAR(*known, chunk.height_at(static_cast<float>(spot.column), static_cast<float>(spot.row)), 0.001F);
    }
}

TEST_F(PlanetGroundTest, HasWaterInItsRivers) {
    const PlanetGround ground{plan_file()};
    auto wet = 0;
    auto levels = 0;
    for (auto row = -3; row <= 3; ++row) {
        const auto piece = piece_at(kNorth + 0.02 * row, kEast, 10);
        const auto heights = ground.heights(piece);
        const auto water = ground.water(piece);
        for (std::size_t i = 0; water && i < water->levels().size(); ++i) {
            if (water->levels()[i] != WaterSheet::kNone) {
                const auto land = heights[i / 33 * 4 * 129 + i % 33 * 4];
                ++levels;
                wet += static_cast<double>(land) < water->levels()[i] / PlanetGround::kStepsPerMetre ? 1 : 0;
            }
        }
    }
    EXPECT_GT(levels, 100);
    // The rest lies on the banks.
    EXPECT_GT(wet, levels / 4);
}

TEST_F(PlanetGroundTest, KnowsWaterWhereItIsDrawn) {
    const PlanetGround ground{plan_file()};
    auto drawn = 0;
    auto known = 0;
    for (auto row = -3; row <= 3; ++row) {
        const auto piece = piece_at(kInland.north + 0.02 * row, kInland.east, 10);
        const auto heights = ground.heights(piece);
        const auto water = ground.water(piece);
        for (std::size_t i = 0; water && i < water->levels().size(); ++i) {
            const auto land = static_cast<double>(heights[i / 33 * 4 * 129 + i % 33 * 4]);
            const auto level = water->levels()[i] / PlanetGround::kStepsPerMetre;
            // Deep enough to be no bank.
            if (water->levels()[i] == WaterSheet::kNone || land > level - 1.0) {
                continue;
            }
            ++drawn;
            const auto here = ground.known_water(
                piece.direction_at({static_cast<double>(i % 33) * 4.0, static_cast<double>(i / 33) * 4.0}));
            known += here && std::abs(*here - level) < 0.5 ? 1 : 0;
        }
    }
    EXPECT_GT(drawn, 20);
    EXPECT_EQ(known, drawn);
}

TEST_F(PlanetGroundTest, AreasMeetWithoutAStep) {
    const Planet planet{plan_file()};
    const Channels channels{planet.plan(), planet.surface().lakes()};
    const auto& surface = planet.surface();
    const LocalMap map{Places::direction_at(24.6, -41.5)};
    const std::atomic<bool> should_stop = false;
    const auto area_at = [&](double x) { return channels.area_at(surface.spot(map.direction_at(x, 0.0), 1.0)); };
    auto borders = 0;
    for (auto x = 0.0; borders < 2 && x < 60'000.0; x += 20.0) {
        const auto here = area_at(x);
        const auto next = area_at(x + 20.0);
        if (here == next || here == Channels::kNoArea || next == Channels::kNoArea) {
            continue;
        }
        ++borders;
        const auto one = Catchment::make(planet.plan(), channels, surface, here, Catchment::kCellMetres, should_stop);
        const auto other = Catchment::make(planet.plan(), channels, surface, next, Catchment::kCellMetres, should_stop);
        const auto direction = map.direction_at(x + 10.0, 0.0);
        const auto spot = surface.spot(direction, 1.0);
        EXPECT_NEAR(one->height(direction, spot), other->height(direction, spot), 0.5);
    }
    EXPECT_EQ(borders, 2);
}

}  // namespace
}  // namespace vw::nature
