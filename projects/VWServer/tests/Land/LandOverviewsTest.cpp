#include <VWServer/Land/LandOverviews.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <string>

namespace vw::server {
namespace {

const wire::WorldPosition kStart{0, 0, wire::Vec3{512, 0, 512}};

class LandOverviewsTest : public testing::Test {
protected:
    static OverviewTileId near_tile(std::int64_t x, std::int64_t z) {
        return {.level = OverviewTileId::kNear, .x = x, .z = z};
    }
    static OverviewTileId far_tile(std::int64_t x, std::int64_t z) {
        return {.level = OverviewTileId::kFar, .x = x, .z = z};
    }
    void flatten(const TerrainChunkId& id, std::int32_t centimetres) {
        store_.reshape(id, std::vector<std::int32_t>(TerrainChunk::kSampleCount, centimetres));
    }

    LandStore store_{nature::LandGenerator{7, kStart}};
    LandOverviews overviews_{store_, 2};
};

TEST_F(LandOverviewsTest, ShowsTheLandThatPeopleWalkOn) {
    for (const auto& tile : {near_tile(0, 0), near_tile(-1, -1), far_tile(-1, -1), far_tile(0, 0)}) {
        const auto land = overviews_.get(tile).land();
        const auto step = static_cast<float>(tile.step_metres());
        for (const auto x : std::initializer_list<std::size_t>{0, 5, 127}) {
            for (const auto z : std::initializer_list<std::size_t>{0, 77, 127}) {
                const auto place = moved_by(tile.corner(), {static_cast<float>(x) * step, 0,
                                                            static_cast<float>(z) * step});
                EXPECT_NEAR(land->sample(x, z), store_.height_at(place),
                            OverviewTile::height_unit(tile.level) / 2 + 0.006F)
                    << int{tile.level} << ": " << x << ", " << z;
            }
        }
    }
}

TEST_F(LandOverviewsTest, KeepsLakesWhereSomeoneDigs) {
    auto lakes = 0;
    for (std::int64_t i = 0; i < 9; ++i) {
        const auto tile = far_tile(i % 3 - 1, i / 3 - 1);
        const auto water = store_.generator().generate(tile).water();
        if (!water) {
            continue;
        }
        ++lakes;
        flatten({tile.x * tile.step_metres(), tile.z * tile.step_metres()}, -500);
        const auto land = overviews_.get(tile).land();
        EXPECT_EQ(land->version(), nature::LandGenerator::kFirstVersion + 1);
        ASSERT_TRUE(land->water());
        EXPECT_TRUE(std::ranges::equal(land->water()->levels(), water->levels()));
    }
    EXPECT_GT(lakes, 0);
}

TEST_F(LandOverviewsTest, NeighboursShareTheirEdges) {
    constexpr auto kLast = OverviewTile::kSamplesPerSide - 1;
    for (const auto level : {OverviewTileId::kNear, OverviewTileId::kFar}) {
        const auto left = overviews_.get({level, -1, 0}).land();
        const auto right = overviews_.get({level, 0, 0}).land();
        for (std::size_t z = 0; z <= kLast; ++z) {
            EXPECT_EQ(left->sample(kLast, z), right->sample(0, z));
        }
    }
}

TEST_F(LandOverviewsTest, ShowsWhatPeopleChangedUnderANewVersion) {
    const auto before = overviews_.version_of(near_tile(-1, 0));
    const auto elsewhere = overviews_.version_of(near_tile(0, 0));
    ASSERT_TRUE(overviews_.get(near_tile(-1, 0)).land());
    EXPECT_TRUE(overviews_.has_ready(near_tile(-1, 0)));

    flatten({-8, 2}, 4'000);
    flatten({-8, 2}, 4'800);
    EXPECT_EQ(overviews_.version_of(near_tile(-1, 0)), before + 2);
    EXPECT_EQ(overviews_.version_of(near_tile(0, 0)), elsewhere);
    EXPECT_FALSE(overviews_.has_ready(near_tile(-1, 0)));

    const auto near = overviews_.get(near_tile(-1, 0)).land();
    EXPECT_EQ(near->version(), before + 2);
    EXPECT_NEAR(near->sample(0, 32), 48.0F, 0.05F);
    EXPECT_NEAR(near->sample(16, 48), 48.0F, 0.05F);
    EXPECT_LT(near->sample(17, 48), 40.0F);
    const auto far = overviews_.get(far_tile(-1, 0)).land();
    EXPECT_NEAR(far->sample(112, 4), 48.0F, 0.33F);
}

TEST_F(LandOverviewsTest, KeepsOnlyTheOnesUsedLast) {
    static_cast<void>(overviews_.get(near_tile(0, 0)));
    static_cast<void>(overviews_.get(near_tile(1, 0)));
    static_cast<void>(overviews_.get(near_tile(0, 0)));
    static_cast<void>(overviews_.get(near_tile(2, 0)));
    EXPECT_TRUE(overviews_.has_ready(near_tile(0, 0)));
    EXPECT_FALSE(overviews_.has_ready(near_tile(1, 0)));
    EXPECT_TRUE(overviews_.has_ready(near_tile(2, 0)));
}

TEST_F(LandOverviewsTest, FitsIntoTwoChunksWorthOfBytes) {
    for (const auto& tile : {near_tile(0, -1), near_tile(0, 1), far_tile(0, -1), far_tile(-1, 0)}) {
        const auto bytes = overviews_.get(tile).packed_size();
        RecordProperty("bytes_" + std::to_string(tile.level) + "_" + std::to_string(tile.z),
                       static_cast<int>(bytes));
        EXPECT_LT(bytes, 32U * 1024) << int{tile.level} << " at " << tile.x << ", " << tile.z;
    }
}

}  // namespace
}  // namespace vw::server
