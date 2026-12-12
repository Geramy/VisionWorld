#include <VWBot/Land/LandCheck.hpp>

#include <gtest/gtest.h>

namespace vw::bot {
namespace {

std::shared_ptr<const TerrainChunk> flat(const TerrainChunkId& id, std::int32_t height,
                                         std::uint32_t version = 1) {
    return std::make_shared<const TerrainChunk>(
        id, version, std::vector<std::int32_t>(TerrainChunk::kSampleCount, height));
}

TEST(LandCheckTest, FindsLandThatDoesNotMeet) {
    TerrainMap land;
    land.put(flat({0, 0}, 5));
    land.put(flat({1, 0}, 5));
    land.put(flat({0, 1}, 5));
    EXPECT_EQ(LandCheck::count_gaps(land), 0U);
    land.put(flat({0, 0}, 6));
    EXPECT_EQ(LandCheck::count_gaps(land), 2U);
}

TEST(LandCheckTest, ComparesOnlyTheSameVersion) {
    TerrainMap a;
    TerrainMap b;
    a.put(flat({0, 0}, 5));
    b.put(flat({0, 0}, 6, 2));
    EXPECT_EQ(LandCheck::count_differences(a, b), 0U);
    b.put(flat({0, 0}, 6));
    EXPECT_EQ(LandCheck::count_differences(a, b), 1U);
}

TEST(LandCheckTest, NeedsLandOnAllSides) {
    const wire::WorldPosition place{0, 0, wire::Vec3{5, 0, 5}};
    TerrainMap land;
    for (std::int64_t z = -1; z <= 1; ++z) {
        for (std::int64_t x = -1; x <= 1; ++x) {
            EXPECT_FALSE(LandCheck::surrounds(land, place));
            land.put(flat({x, z}, 0));
        }
    }
    EXPECT_TRUE(LandCheck::surrounds(land, place));
}

}  // namespace
}  // namespace vw::bot
