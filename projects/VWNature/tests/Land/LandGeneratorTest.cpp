#include <VWNature/Land/LandGenerator.hpp>

#include <VWNature/Land/LandNoise.hpp>
#include <VWNature/Shape/LandAreas.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Terrain/HeightCodec.hpp>
#include <VWShared/Terrain/TerrainMap.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <limits>
#include <memory>
#include <span>
#include <thread>

namespace vw::nature {
namespace {

const wire::WorldPosition kStart{0, 0, wire::Vec3{512, 0, 512}};

class LandGeneratorTest : public testing::Test {
protected:
    std::shared_ptr<const TerrainChunk> chunk(const TerrainChunkId& id) {
        return std::make_shared<const TerrainChunk>(generator_.generate(id));
    }

    /// At a place in metres east and south of the start.
    float height(float east, float south) {
        const auto place = moved_by(kStart, {east, 0, south});
        TerrainMap map;
        map.put(chunk(TerrainChunkId::containing(place)));
        return *map.height_at(place);
    }

    /// A chunk with the border of an area in it, `way` from the start along the equator.
    static TerrainChunkId border_chunk(std::int64_t way) {
        const LandAreas areas{42};
        TerrainChunkId id{4, 4};
        while (areas.at(static_cast<double>(id.x * 128 - 512), 0.0).area.id == LandAreaId{}) {
            id.x += way;
        }
        return id;
    }

    static std::uint64_t digest(std::span<const std::int32_t> heights) {
        std::uint64_t sum = 0;
        for (const auto height : heights) {
            sum = LandNoise::mixed(sum ^ static_cast<std::uint32_t>(height));
        }
        return sum;
    }

    LandGenerator generator_{42, kStart};
};

TEST_F(LandGeneratorTest, HasAFlatStartMountainsToTheNorthAndSeaToTheEast) {
    for (const auto metres : {0.0F, 2.0F, 4.0F}) {
        EXPECT_NEAR(height(metres, 0), 0.0F, 0.01F);
    }
    EXPECT_LT(height(300, 0), kSeaLevelMetres);
    auto highest = 0.0F;
    for (auto east = -500.0F; east < 500.0F; east += 50.0F) {
        highest = std::max(highest, height(east, -500));
    }
    EXPECT_GT(highest, 60.0F);
}

TEST_F(LandGeneratorTest, NeighboursShareTheirEdges) {
    constexpr auto kLast = TerrainChunk::kSamplesPerSide - 1;
    // The last two lie where areas meet.
    for (const auto& id : {TerrainChunkId{3, 3}, TerrainChunkId{-1, -1}, TerrainChunkId{7, 0},
                           border_chunk(1), border_chunk(-1)}) {
        const auto here = chunk(id);
        const auto east = chunk({id.x + 1, id.z});
        const auto south = chunk({id.x, id.z + 1});
        for (std::size_t i = 0; i <= kLast; ++i) {
            ASSERT_EQ(here->sample(kLast, i), east->sample(0, i));
            ASSERT_EQ(here->sample(i, kLast), south->sample(i, 0));
        }
    }
}

TEST_F(LandGeneratorTest, TilesOfAllSizesAgreeAlsoWhereAreasMeet) {
    for (const auto way : {1, -1}) {
        const auto place = border_chunk(way).corner();
        const auto near = OverviewTileId::containing(OverviewTileId::kNear, place);
        const auto far = OverviewTileId::containing(OverviewTileId::kFar, place);
        for (const auto& tile : {near, far}) {
            const auto land = generator_.generate(tile);
            const auto east = generator_.generate(OverviewTileId{tile.level, tile.x + 1, tile.z});
            for (std::size_t i = 0; i < OverviewTile::kSamplesPerSide; ++i) {
                ASSERT_EQ(land.sample(128, i), east.sample(0, i));
            }
            for (std::size_t i = 0; i < 128; i += 16) {
                const auto metres = static_cast<float>(i) * static_cast<float>(tile.step_metres());
                const auto spot = moved_by(tile.corner(), {metres, 0, metres});
                ASSERT_NEAR(land.sample(i, i),
                            generator_.ground_at(TerrainChunkId::containing(spot), 0.0F, 0.0F),
                            OverviewTile::height_unit(tile.level) / 2 + 0.006F);
            }
        }
    }
}

/// These numbers are the same on every processor. Whoever changes them moves the ground
/// under everyone, and has to raise LandGenerator::kShape.
TEST_F(LandGeneratorTest, TheShapeNeverChangesByAccident) {
    EXPECT_EQ(LandGenerator::kShape, 1);
    EXPECT_EQ(digest(generator_.generate(TerrainChunkId{4, 4}).heights()), 11694338810990150441U);
    EXPECT_EQ(digest(generator_.generate(TerrainChunkId{2, -1}).heights()), 2202283029460154853U);
    const OverviewTileId near_tile{OverviewTileId::kNear, -3, 1};
    EXPECT_EQ(digest(generator_.generate(near_tile).heights()), 18046647289622578820U);
    const OverviewTileId far_tile{OverviewTileId::kFar, -1, -1};
    const auto far_land = generator_.generate(far_tile);
    EXPECT_EQ(digest(far_land.heights()), 6656507113977000808U);
    ASSERT_TRUE(far_land.water());
    EXPECT_EQ(digest(far_land.water()->levels()), 15184931803021668211U);
}

TEST_F(LandGeneratorTest, NobodyWaitsWhoAsksFirst) {
    const TerrainChunkId id{4, 4};
    ASSERT_FALSE(generator_.is_ready(id));
    for (auto i = 0; i < 6'000 && !generator_.is_ready(id); ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds{10});
    }
    EXPECT_TRUE(generator_.is_ready(id));
    EXPECT_TRUE(LandGenerator{generator_}.is_ready(id)) << "copies share what was worked out";
}

TEST_F(LandGeneratorTest, TheSeedDecidesEverything) {
    const TerrainChunkId id{2, -3};
    const auto same = LandGenerator{42, kStart}.generate(id);
    EXPECT_TRUE(std::ranges::equal(chunk(id)->heights(), same.heights()));
    const auto other = LandGenerator{43, kStart}.generate(id);
    EXPECT_FALSE(std::ranges::equal(chunk(id)->heights(), other.heights()));
}

TEST_F(LandGeneratorTest, ReachesTheEndOfTheWorld) {
    constexpr auto kLast = std::numeric_limits<std::int32_t>::max();
    const auto id = TerrainChunkId::containing({kLast, -kLast, wire::Vec3{1023, 0, 0}});
    EXPECT_NO_THROW(static_cast<void>(generator_.generate(id)));
}

TEST_F(LandGeneratorTest, PacksSmall) {
    std::size_t bytes = 0;
    for (std::int64_t z = -4; z <= 4; ++z) {
        for (std::int64_t x = -4; x <= 4; ++x) {
            bytes += HeightCodec::pack(chunk({4 + x, 4 + z})->heights()).size();
        }
    }
    RecordProperty("average_bytes", static_cast<int>(bytes / 81));
    EXPECT_LT(bytes / 81, 10'000U);
}

}  // namespace
}  // namespace vw::nature
