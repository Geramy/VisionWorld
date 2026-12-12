#include <VWServer/Nature/LandArea.hpp>

#include <VWShared/Terrain/TerrainChunk.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <utility>

namespace vw::server {
namespace {

class LandAreaTest : public testing::Test {
protected:
    static void SetUpTestSuite() {
        const std::atomic<bool> never = false;
        area_ = LandArea::make(LandPlan{kSeed}, StartHill{kSeed}, FineGround{kSeed}, {}, never);
    }
    static void TearDownTestSuite() { area_.reset(); }

    [[nodiscard]] double height(double x, double z) { return area_->height(x, z, memory_); }

    static constexpr std::uint64_t kSeed = 1;
    static inline std::shared_ptr<const LandArea> area_;
    FineGround::Memory memory_;
};

TEST_F(LandAreaTest, RiversNeverRunUphill) {
    std::map<std::pair<float, float>, float> level_at;
    auto highest = 0.0F;
    for (const auto& reach : area_->rivers().reaches()) {
        ASSERT_LE(reach.next_level, reach.level);
        ASSERT_LE(reach.level - reach.next_level, 40.0F);
        highest = std::max(highest, reach.level);
        const auto [start, is_new] = level_at.try_emplace({reach.x, reach.z}, reach.level);
        start->second = std::max(start->second, reach.level);
    }
    auto ends = 0;
    for (const auto& reach : area_->rivers().reaches()) {
        const auto next = level_at.find({reach.next_x, reach.next_z});
        if (next == level_at.end()) {
            ++ends;
            continue;
        }
        EXPECT_LE(next->second, reach.next_level + 0.35F) << "at " << reach.next_x << ", " << reach.next_z;
    }
    EXPECT_GT(highest, 30.0F);
    EXPECT_LT(ends, static_cast<int>(area_->rivers().reaches().size()) / 10);
}

TEST_F(LandAreaTest, TheGroundFollowsTheRiverBeds) {
    const auto& rivers = area_->rivers();
    for (const auto& reach : rivers.reaches()) {
        const auto x = rivers.corner_x() + double{reach.x};
        const auto z = rivers.corner_z() + double{reach.z};
        const auto bed = double{reach.level} - Rivers::depth(double{reach.half_width});
        ASSERT_LE(rivers.cut(x, z, 500.0), bed + 0.01);
        ASSERT_LE(rivers.cut(x, z, -500.0), bed + 0.01);
    }
}

TEST_F(LandAreaTest, TheStartStaysAsItWas) {
    const StartHill hill{kSeed};
    for (auto x = -60.0; x <= 60.0; x += 3.0) {
        for (auto z = -60.0; z <= 60.0; z += 3.0) {
            if (x * x + z * z <= StartHill::kRadius * StartHill::kRadius) {
                ASSERT_DOUBLE_EQ(height(x, z), hill.height(x, z) - double{kSeaLevelMetres});
                ASSERT_GT(height(x, z), 1.0);
            }
        }
    }
    for (auto x = -4.0; x <= 4.0; x += 1.0) {
        EXPECT_NEAR(height(x, 0.0), 18.0, 0.01);
    }
}

TEST_F(LandAreaTest, TheStartSeesTheSeaAndMountains) {
    EXPECT_LT(height(300.0, 0.0), 0.0);
    auto highest = 0.0;
    for (auto x = -500.0; x <= 500.0; x += 20.0) {
        for (auto z = -500.0; z <= 500.0; z += 20.0) {
            highest = std::max(highest, height(x, z));
        }
    }
    EXPECT_GT(highest, 100.0);
}

TEST_F(LandAreaTest, StopsWhenAsked) {
    const std::atomic<bool> now = true;
    EXPECT_EQ(LandArea::make(LandPlan{kSeed}, StartHill{kSeed}, FineGround{kSeed}, {}, now),
              nullptr);
}

}  // namespace
}  // namespace vw::server
