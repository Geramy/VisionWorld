#include <VWServer/Land/LandGenerator.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Terrain/HeightCodec.hpp>
#include <VWShared/Terrain/TerrainMap.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <limits>
#include <memory>

namespace vw::server {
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

    LandGenerator generator_{42, kStart};
};

TEST_F(LandGeneratorTest, HasAFlatStartMountainsToTheNorthAndSeaToTheEast) {
    for (const auto metres : {0.0F, 2.0F, 4.0F}) {
        EXPECT_NEAR(height(metres, 0), 0.0F, 0.01F);
    }
    auto highest = 0.0F;
    for (auto east = -2'000.0F; east < 0.0F; east += 50.0F) {
        highest = std::max(highest, height(east, -600));
        EXPECT_LT(std::abs(height(east, 600)), 25.0F);
        EXPECT_LT(height(300 - east, 600), kSeaLevelMetres);
    }
    EXPECT_GT(highest, 80.0F);
}

TEST_F(LandGeneratorTest, NeighboursShareTheirEdges) {
    constexpr auto kLast = TerrainChunk::kSamplesPerSide - 1;
    for (const TerrainChunkId id : {TerrainChunkId{3, 3}, TerrainChunkId{-1, -1}, TerrainChunkId{7, 0}}) {
        const auto here = chunk(id);
        const auto east = chunk({id.x + 1, id.z});
        const auto south = chunk({id.x, id.z + 1});
        for (std::size_t i = 0; i <= kLast; ++i) {
            ASSERT_EQ(here->sample(kLast, i), east->sample(0, i));
            ASSERT_EQ(here->sample(i, kLast), south->sample(i, 0));
        }
    }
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
}  // namespace vw::server
