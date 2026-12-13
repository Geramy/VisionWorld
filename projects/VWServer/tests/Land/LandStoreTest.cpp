#include "../../../VWNature/tests/Planet/SmallPlanet.hpp"

#include <VWServer/Land/LandStore.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Terrain/LandSpot.hpp>

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::server {
namespace {

using globe::PieceId;

class LandStoreTest : public testing::Test {
protected:
    static constexpr auto kFirst = nature::LandMaker::kFirstVersion;

    static std::vector<std::int32_t> flat(std::int32_t height) {
        return std::vector<std::int32_t>(TerrainChunk::kSampleCount, height);
    }
    static PieceId piece(std::uint32_t column) {
        return {.patch = 4, .level = PieceId::kFinest, .column = 9'000 + column, .row = 8'000};
    }
};

TEST_F(LandStoreTest, DropsUntouchedLandAndMakesItAgain) {
    LandStore store{nature::LandMaker{}, 3};
    const auto first = store.get(piece(0)).chunk();
    for (const auto column : {1U, 2U, 0U, 3U}) {
        static_cast<void>(store.get(piece(column)));
    }
    EXPECT_TRUE(store.has_ready(piece(0)));
    EXPECT_FALSE(store.has_ready(piece(1))) << "the one unused for longest";

    for (const auto column : {1U, 2U, 3U}) {
        static_cast<void>(store.get(piece(column)));
    }
    EXPECT_FALSE(store.has_ready(piece(0)));
    EXPECT_TRUE(std::ranges::equal(store.get(piece(0)).chunk()->heights(), first->heights()));
}

TEST_F(LandStoreTest, KnowsTheSameHeightsAndWaterWithoutMakingTheLand) {
    const auto maker = nature::SmallPlanet::land();
    const auto shore = nature::SmallPlanet::place_where(maker, [](float metres) { return metres > 5.0F && metres < 60.0F; });
    for (int i = 0; i < 60; ++i) {
        const auto place = moved_by(shore, {static_cast<float>(i * 97 % 1'000), 0,
                                            static_cast<float>(i * 61 % 1'000)});
        const auto id = LandSpot::at(place).piece;
        LandStore store{maker};
        const auto height = store.height_at(place);
        const auto water = store.known_water_at(place);
        EXPECT_FALSE(store.has_ready(id));
        static_cast<void>(store.get(id));
        EXPECT_NEAR(store.height_at(place), height, 0.001F);
        EXPECT_NEAR(store.known_water_at(place), water, water > kSeaLevelMetres ? 0.3F : 0.0F);
    }
}

TEST_F(LandStoreTest, WaterStaysWhereSomeoneDigs) {
    const auto maker = nature::SmallPlanet::land();
    const auto lake = nature::SmallPlanet::place_in_lake(maker);
    LandStore store{maker};
    const auto id = LandSpot::at(lake).piece;
    static_cast<void>(store.get(id));
    const auto level = store.known_water_at(lake);
    EXPECT_EQ(*store.known_footing_at(lake), std::max(*store.known_height_at(lake), level - 1.0F));
    store.reshape(id, flat(-2'000));
    EXPECT_EQ(store.known_water_at(lake), level);
    EXPECT_EQ(*store.known_footing_at(lake), level - 1.0F);
}

TEST_F(LandStoreTest, KeepsChangedLandUnderANewVersion) {
    LandStore store{nature::LandMaker{}, 3};
    const auto changed = piece(50);
    EXPECT_EQ(store.version_of(changed), kFirst);
    store.reshape(changed, flat(250));
    EXPECT_EQ(store.version_of(changed), kFirst + 1);
    EXPECT_EQ(store.change_count(), 1U);
    for (std::uint32_t column = 0; column < 10; ++column) {
        static_cast<void>(store.get(piece(column)));
    }
    EXPECT_EQ(store.height_at(middle_of(changed)), 2.5F);
    store.reshape(changed, flat(300));
    EXPECT_EQ(store.get(changed).chunk()->version(), kFirst + 2);
}

}  // namespace
}  // namespace vw::server
