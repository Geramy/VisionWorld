#include "../../../VWNature/tests/Planet/SmallPlanet.hpp"

#include <VWServer/Land/LandOverviews.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Terrain/LandSpot.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <string>

namespace vw::server {
namespace {

using globe::PieceId;

class LandOverviewsTest : public testing::Test {
protected:
    void flatten(const PieceId& id, std::int32_t centimetres) {
        store_.reshape(id, std::vector<std::int32_t>(TerrainChunk::kSampleCount, centimetres));
    }
    static PieceId near_tile(std::uint32_t column) {
        return {.patch = 1, .level = OverviewTile::kNear, .column = 1'000 + column, .row = 1'100};
    }
    /// A finest piece in a tile, counted from where its columns and rows begin.
    static PieceId chunk_in(const PieceId& tile, std::uint32_t column, std::uint32_t row) {
        const auto along = 1U << (PieceId::kFinest - tile.level);
        return {.patch = tile.patch, .level = PieceId::kFinest, .column = tile.column * along + column,
                .row = tile.row * along + row};
    }

    nature::LandMaker maker_ = nature::SmallPlanet::land();
    wire::WorldPosition hills_ = nature::SmallPlanet::place_where(maker_, [](float metres) { return metres > 200.0F; });
    LandStore store_{maker_};
    LandOverviews overviews_{store_, 2};
};

TEST_F(LandOverviewsTest, ShowsTheLandThatPeopleWalkOn) {
    const auto tile = LandSpot::at(hills_, OverviewTile::kNear).piece;
    const auto land = overviews_.get(tile).land();
    auto worst = 0.0F;
    for (const auto column : std::initializer_list<std::uint32_t>{0, 5, 127}) {
        for (const auto row : std::initializer_list<std::uint32_t>{0, 77, 127}) {
            const auto place = position_of(globe::Place::above(tile.direction_at(column, row), 0.0));
            worst = std::max(worst, std::abs(land->sample(column, row) - store_.height_at(place)));
        }
    }
    EXPECT_LT(worst, 2.0F) << "small hollows do not show from far away";
}

TEST_F(LandOverviewsTest, NeighboursShareTheirEdges) {
    constexpr auto kLast = OverviewTile::kSamplesPerSide - 1;
    for (const auto level : {OverviewTile::kNear, OverviewTile::kFar}) {
        const auto tile = LandSpot::at(hills_, level).piece;
        const auto left = overviews_.get(tile).land();
        const auto right =
            overviews_.get({.patch = tile.patch, .level = level, .column = tile.column + 1, .row = tile.row}).land();
        for (std::size_t row = 0; row <= kLast; ++row) {
            EXPECT_EQ(left->sample(kLast, row), right->sample(0, row));
        }
    }
}

TEST_F(LandOverviewsTest, ShowsWhatPeopleChangedUnderANewVersion) {
    const auto tile = LandSpot::at(hills_, OverviewTile::kNear).piece;
    const auto beside = tile.beyond(globe::PatchNet::Side::FirstRow);
    const auto changed = chunk_in(tile, 0, 2);
    const auto before = overviews_.version_of(tile);
    const auto elsewhere = overviews_.version_of(beside);
    ASSERT_TRUE(overviews_.get(tile).land());
    EXPECT_TRUE(overviews_.has_ready(tile));

    flatten(changed, 400'000);
    flatten(changed, 480'000);
    EXPECT_EQ(overviews_.version_of(tile), before + 2);
    EXPECT_EQ(overviews_.version_of(beside), elsewhere);
    EXPECT_FALSE(overviews_.has_ready(tile));

    const auto near = overviews_.get(tile).land();
    EXPECT_EQ(near->version(), before + 2);
    EXPECT_NEAR(near->sample(0, 32), 4'800.0F, 0.05F);
    EXPECT_NEAR(near->sample(16, 48), 4'800.0F, 0.05F);
    EXPECT_LT(near->sample(17, 48), 4'700.0F);
    const auto far_tile = changed.within(OverviewTile::kFar);
    const auto first = chunk_in(far_tile, 0, 0);
    const auto far = overviews_.get(far_tile).land();
    EXPECT_NEAR(far->sample((changed.column - first.column) * 2, (changed.row - first.row) * 2), 4'800.0F, 0.33F);
}

TEST_F(LandOverviewsTest, KeepsOnlyTheOnesUsedLast) {
    for (const auto column : {0U, 1U, 0U, 2U}) {
        static_cast<void>(overviews_.get(near_tile(column)));
    }
    EXPECT_TRUE(overviews_.has_ready(near_tile(0)));
    EXPECT_FALSE(overviews_.has_ready(near_tile(1)));
    EXPECT_TRUE(overviews_.has_ready(near_tile(2)));
}

TEST_F(LandOverviewsTest, FitsIntoTwoChunksWorthOfBytes) {
    for (const auto level : {OverviewTile::kNear, OverviewTile::kFar}) {
        const auto tile = LandSpot::at(hills_, level).piece;
        const auto bytes = overviews_.get(tile).packed_size();
        RecordProperty("bytes_" + std::to_string(level), static_cast<int>(bytes));
        EXPECT_LT(bytes, 32U * 1024) << int{level};
    }
}

}  // namespace
}  // namespace vw::server
