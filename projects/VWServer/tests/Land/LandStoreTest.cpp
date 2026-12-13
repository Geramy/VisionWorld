#include <VWServer/Land/LandStore.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::server {
namespace {

const wire::WorldPosition kStart{0, 0, wire::Vec3{512, 0, 512}};

class LandStoreTest : public testing::Test {
protected:
    static std::vector<std::int32_t> flat(std::int32_t height) {
        return std::vector<std::int32_t>(TerrainChunk::kSampleCount, height);
    }

    nature::LandGenerator generator_{1, kStart};
    LandStore store_{generator_, 3};
};

TEST_F(LandStoreTest, DropsUntouchedLandAndMakesItAgain) {
    const auto first = store_.get({0, 0}).chunk();
    for (std::int64_t x = 1; x <= 2; ++x) {
        static_cast<void>(store_.get({x, 0}));
    }
    static_cast<void>(store_.get({0, 0}));
    static_cast<void>(store_.get({3, 0}));
    EXPECT_TRUE(store_.has_ready({0, 0}));
    EXPECT_FALSE(store_.has_ready({1, 0})) << "the one unused for longest";

    static_cast<void>(store_.get({1, 0}));
    static_cast<void>(store_.get({2, 0}));
    static_cast<void>(store_.get({3, 0}));
    EXPECT_FALSE(store_.has_ready({0, 0}));
    EXPECT_TRUE(std::ranges::equal(store_.get({0, 0}).chunk()->heights(), first->heights()));
}

TEST_F(LandStoreTest, KnowsTheSameHeightsWithoutMakingTheLand) {
    for (const auto& place : {wire::Vec3{3.25F, 0, 7.5F}, wire::Vec3{3.75F, 0, 7.5F},
                              wire::Vec3{127.9F, 0, 127.9F}, wire::Vec3{640, 0, 0},
                              wire::Vec3{1023.9F, 0, 100.1F}}) {
        for (const auto sector : {-3, 0, 2}) {
            const wire::WorldPosition position{0, sector, place};
            const auto id = TerrainChunkId::containing(position);
            LandStore store{generator_};
            const auto before = store.height_at(position);
            EXPECT_FALSE(store.has_ready(id));
            static_cast<void>(store.get(id));
            EXPECT_EQ(store.height_at(position), before) << place.x() << ", sector " << sector;
        }
    }
}

TEST_F(LandStoreTest, KnowsTheSameWaterWithAndWithoutTheLand) {
    // Around a lake 4 km south of the start.
    auto places = 0;
    for (std::int64_t i = 0; i < 36; ++i) {
        const TerrainChunkId id{i % 6 + 1, i / 6 + 34};
        const auto water = generator_.generate(id).water();
        if (!water) {
            continue;
        }
        for (const auto& spot : {wire::Vec3{1.0F, 0, 2.0F}, wire::Vec3{50.5F, 0, 77.0F},
                                 wire::Vec3{63.0F, 0, 65.0F}, wire::Vec3{126.0F, 0, 127.0F}}) {
            const auto place = moved_by(id.corner(), spot);
            LandStore store{generator_};
            const auto before = store.known_water_at(place);
            static_cast<void>(store.get(id));
            ASSERT_EQ(store.known_water_at(place), before);
            if (before > kSeaLevelMetres) {
                ++places;
                const auto height = *store.known_height_at(place);
                EXPECT_EQ(*store.known_footing_at(place), std::max(height, before - 1.0F));
                store.reshape(id, flat(-2'000));
                EXPECT_EQ(store.known_water_at(place), before) << "water stays where someone digs";
                EXPECT_EQ(*store.known_footing_at(place), before - 1.0F);
            }
        }
    }
    EXPECT_GT(places, 2);
}

TEST_F(LandStoreTest, KeepsChangedLandUnderANewVersion) {
    EXPECT_EQ(store_.version_of({5, 5}), nature::LandGenerator::kFirstVersion);
    store_.reshape({5, 5}, flat(250));
    EXPECT_EQ(store_.version_of({5, 5}), nature::LandGenerator::kFirstVersion + 1);
    EXPECT_EQ(store_.change_count(), 1U);
    for (std::int64_t x = 0; x < 10; ++x) {
        static_cast<void>(store_.get({x, 0}));
    }
    EXPECT_EQ(store_.height_at({0, 0, wire::Vec3{700, 0, 700}}), 2.5F);
    store_.reshape({5, 5}, flat(300));
    EXPECT_EQ(store_.get({5, 5}).chunk()->version(), nature::LandGenerator::kFirstVersion + 2);
}

}  // namespace
}  // namespace vw::server
