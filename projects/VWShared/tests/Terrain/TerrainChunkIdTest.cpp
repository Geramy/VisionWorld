#include <VWShared/Terrain/TerrainChunkId.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <limits>

namespace vw {
namespace {

constexpr auto kFirstSector = std::numeric_limits<std::int32_t>::min();
constexpr auto kLastSector = std::numeric_limits<std::int32_t>::max();

TEST(TerrainChunkIdTest, ContinuesAcrossSectors) {
    EXPECT_EQ(TerrainChunkId::containing({0, 0, wire::Vec3{127.9F, 3, 128}}), (TerrainChunkId{0, 1}));
    EXPECT_EQ(TerrainChunkId::containing({1, -1, wire::Vec3{0, 3, 1023.9F}}), (TerrainChunkId{8, -1}));
}

TEST(TerrainChunkIdTest, TheCornerLiesInsideItsChunk) {
    for (const auto sector : {kFirstSector, -1, 0, 1, kLastSector}) {
        for (const auto local : {0.0F, 128.0F, 1000.0F}) {
            const wire::WorldPosition position{sector, sector, wire::Vec3{local, 0, local}};
            const auto id = TerrainChunkId::containing(position);
            EXPECT_TRUE(id.is_valid());
            EXPECT_TRUE(is_valid(id.corner()));
            EXPECT_EQ(TerrainChunkId::containing(id.corner()), id);
            const auto inside = offset_between(id.corner(), position);
            EXPECT_GE(inside.x(), 0.0F);
            EXPECT_LT(inside.x(), 128.0F);
        }
    }
}

TEST(TerrainChunkIdTest, KnowsWhereTheWorldEnds) {
    const auto last = TerrainChunkId::containing({kLastSector, kFirstSector, wire::Vec3{1023, 0, 0}});
    EXPECT_TRUE(last.is_valid());
    EXPECT_FALSE((TerrainChunkId{last.x + 1, last.z}.is_valid()));
    EXPECT_FALSE((TerrainChunkId{last.x, last.z - 1}.is_valid()));
    EXPECT_FALSE((TerrainChunkId{std::numeric_limits<std::int64_t>::min(), 0}.is_valid()));
}

}  // namespace
}  // namespace vw
