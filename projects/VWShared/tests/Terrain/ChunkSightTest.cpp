#include <VWShared/Terrain/ChunkSight.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <limits>

namespace vw {
namespace {

TerrainChunkId in_sector(std::int32_t x, std::int32_t z) {
    return TerrainChunkId::containing({x, z, wire::Vec3{}});
}

TEST(ChunkSightTest, KeepsWhatIsSeenAndALittleMore) {
    const auto player = in_sector(7, -7);
    for (const auto& step : ChunkSight::steps()) {
        EXPECT_TRUE(ChunkSight::keeps({player.x + step.x, player.z + step.z}, player));
    }
    EXPECT_TRUE(ChunkSight::keeps({player.x + ChunkSight::kRadius + 1, player.z}, player));
    EXPECT_FALSE(ChunkSight::keeps({player.x + ChunkSight::kRadius + 2, player.z}, player));
    EXPECT_FALSE(ChunkSight::keeps(
        {player.x + ChunkSight::kRadius + 1, player.z + ChunkSight::kRadius + 1}, player));
}

TEST(ChunkSightTest, LetsGoOfTheLandAtTheOtherEndOfTheWorld) {
    constexpr auto kFirst = std::numeric_limits<std::int32_t>::min();
    constexpr auto kLast = std::numeric_limits<std::int32_t>::max();
    const auto corners = {in_sector(kFirst, kFirst), in_sector(kFirst, kLast),
                          in_sector(kLast, kFirst), in_sector(kLast, kLast), in_sector(0, 0)};
    for (const auto& here : corners) {
        for (const auto& there : corners) {
            EXPECT_EQ(ChunkSight::keeps(there, here), here == there)
                << here.x << ", " << here.z << " and " << there.x << ", " << there.z;
        }
    }
}

}  // namespace
}  // namespace vw
