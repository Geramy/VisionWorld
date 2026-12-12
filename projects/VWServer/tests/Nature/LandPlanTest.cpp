#include <VWServer/Nature/LandPlan.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace vw::server {
namespace {

constexpr auto kApart = 100.0;
constexpr std::size_t kSide = 480;

/// Land and sea in a square of 48 km around the start.
class LandPlanTest : public testing::Test {
protected:
    void SetUp() override {
        for (std::size_t z = 0; z < kSide; ++z) {
            for (std::size_t x = 0; x < kSide; ++x) {
                is_land_.push_back(plan_.lie(metres(x), metres(z)) > 0.0);
            }
        }
    }

    [[nodiscard]] static double metres(std::size_t step) {
        return (static_cast<double>(step) - 0.5 * static_cast<double>(kSide)) * kApart;
    }

    /// The longest coast that follows one line of the grid, in steps. `at(a, b)` is land or
    /// sea at `a` across the line and `b` along it.
    template <typename At>
    [[nodiscard]] static std::size_t longest_straight(const At& at) {
        std::size_t longest = 0;
        for (std::size_t a = 1; a < kSide; ++a) {
            std::size_t run = 0;
            for (std::size_t b = 0; b < kSide; ++b) {
                const auto is_coast = at(a - 1, b) != at(a, b);
                run = is_coast ? run + 1 : 0;
                longest = std::max(longest, run);
            }
        }
        return longest;
    }

    LandPlan plan_{1};
    std::vector<bool> is_land_;
};

TEST_F(LandPlanTest, CoastsAreNeverStraight) {
    const auto down = longest_straight(
        [&](std::size_t x, std::size_t z) { return is_land_[z * kSide + x]; });
    const auto across = longest_straight(
        [&](std::size_t z, std::size_t x) { return is_land_[z * kSide + x]; });
    RecordProperty("longest_metres", static_cast<int>(std::max(down, across) * 100));
    EXPECT_LE(down, 14U);
    EXPECT_LE(across, 14U);
}

TEST_F(LandPlanTest, HasMuchLandAndMuchSea) {
    const auto land = static_cast<double>(std::ranges::count(is_land_, true)) /
                      static_cast<double>(is_land_.size());
    EXPECT_GT(land, 0.15);
    EXPECT_LT(land, 0.6);
}

TEST_F(LandPlanTest, NoLandReachesTheBorderOfItsArea) {
    auto borders = 0;
    for (std::size_t i = 0; i < is_land_.size(); ++i) {
        const auto x = metres(i % kSide);
        const auto z = metres(i / kSide);
        const auto spot = plan_.areas().at(x, z);
        if (spot.to_border < LandPlan::kOnlySea || spot.to_middle > spot.area.radius) {
            ++borders;
            ASSERT_LE(LandPlan::sea_bed(plan_.lie(x, z)), LandPlan::kDeepest) << x << ", " << z;
        } else if (is_land_[i]) {
            ASSERT_LT(std::abs(x - spot.area.x), spot.area.radius + LandAreas::kBend);
            ASSERT_LT(std::abs(z - spot.area.z), spot.area.radius + LandAreas::kBend);
        }
    }
    EXPECT_GT(borders, 1'000);
}

TEST(LandPlanSeedTest, EverySeedHasTheSeaBesideTheStart) {
    for (std::uint64_t seed = 0; seed < 50; ++seed) {
        const LandPlan plan{seed};
        EXPECT_GT(plan.lie(0.0, 0.0), 0.0) << seed;
        EXPECT_LT(plan.lie(300.0, 0.0), 0.0) << seed;
        EXPECT_GT(plan.areas().at(0.0, 0.0).to_border, 1'500.0) << seed;
    }
}

}  // namespace
}  // namespace vw::server
