#include <VWServer/Land/LandStore.hpp>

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

    LandGenerator generator_{1, kStart};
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

TEST_F(LandStoreTest, KeepsChangedLandUnderANewVersion) {
    EXPECT_EQ(store_.version_of({5, 5}), LandGenerator::kFirstVersion);
    store_.reshape({5, 5}, flat(250));
    EXPECT_EQ(store_.version_of({5, 5}), LandGenerator::kFirstVersion + 1);
    EXPECT_EQ(store_.change_count(), 1U);
    for (std::int64_t x = 0; x < 10; ++x) {
        static_cast<void>(store_.get({x, 0}));
    }
    EXPECT_EQ(store_.height_at({0, 0, wire::Vec3{700, 0, 700}}), 2.5F);
    store_.reshape({5, 5}, flat(300));
    EXPECT_EQ(store_.get({5, 5}).chunk()->version(), LandGenerator::kFirstVersion + 2);
}

}  // namespace
}  // namespace vw::server
