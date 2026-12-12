#include <VWServer/Nature/Drainage.hpp>

#include <VWServer/Land/LandNoise.hpp>
#include <VWServer/Nature/WaterWear.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace vw::server {
namespace {

constexpr std::size_t kSide = 60;

/// A round island with hills and hollows.
Relief island() {
    const LandNoise noise{3};
    Relief relief{32.0, 0.0, 0.0, kSide};
    for (std::size_t z = 0; z < kSide; ++z) {
        for (std::size_t x = 0; x < kSide; ++x) {
            const auto east = static_cast<double>(x) - 30.0;
            const auto south = static_cast<double>(z) - 30.0;
            const auto cell = relief.heights.index(x, z);
            if (east * east + south * south < 625.0) {
                relief.is_sea[cell] = 0;
                relief.heights[cell] =
                    static_cast<float>(20.0 + 15.0 * noise.wave(east / 6.0, south / 6.0, 0));
                relief.rise[cell] = 40.0F;
            } else {
                relief.heights[cell] = -20.0F;
            }
        }
    }
    return relief;
}

void expect_all_water_to_reach_the_sea(const Relief& relief, const Drainage& drainage) {
    auto into_sea = 0.0F;
    for (const auto cell : drainage.upwards()) {
        const auto below = drainage.below(cell);
        ASSERT_GT(relief.heights[cell], relief.level(below));
        if (relief.is_sea[below] != 0) {
            into_sea += drainage.water(cell);
        } else {
            ASSERT_GT(drainage.water(below), drainage.water(cell));
        }
    }
    EXPECT_FLOAT_EQ(into_sea, static_cast<float>(drainage.upwards().size()) * 32.0F * 32.0F);
}

TEST(DrainageTest, AllWaterReachesTheSeaFromEveryHollow) {
    auto relief = island();
    const Drainage drainage{relief};
    expect_all_water_to_reach_the_sea(relief, drainage);
}

TEST(DrainageTest, StaysTrueWhileWaterWearsTheLand) {
    auto relief = island();
    WaterWear::wear(relief, 20, 0.25F);
    const Drainage drainage{relief};
    expect_all_water_to_reach_the_sea(relief, drainage);

    auto highest = 0.0F;
    for (const auto cell : drainage.upwards()) {
        highest = std::max(highest, relief.heights[cell]);
    }
    EXPECT_GT(highest, 60.0F) << "the middle rises faster than water can wear it";
    EXPECT_LT(highest, 220.0F);
}

}  // namespace
}  // namespace vw::server
