#include "SmallPlan.hpp"

#include <VWNature/Planet/LakeLevels.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>

namespace vw::nature {
namespace {

class LakeLevelsTest : public testing::Test {
protected:
    void SetUp() override {
        // Two cells beside each other, whose depths are rounded differently.
        plan_.rings.for_each_beside(kLake, 1, [&](std::uint32_t cell) { other_ = cell; });
        for (const auto cell : {kLake, other_}) {
            plan_.height[cell] = 60.0F;
            plan_.lake[cell] = 5.0F;
        }
        plan_.height[other_] = 58.75F;
        plan_.lake[other_] = 6.0F;
    }

    static constexpr std::uint32_t kLake = 1'000;
    PlanetPlan plan_ = SmallPlan::make();
    std::uint32_t other_ = kLake;
};

TEST_F(LakeLevelsTest, ALakeHasOneLevel) {
    const auto plan = PlanFile::read(PlanFile::write(plan_));
    const LakeLevels lakes{plan};
    ASSERT_NE(other_, kLake);
    EXPECT_NEAR(lakes.at(kLake), 64.75, 0.001);
    EXPECT_EQ(lakes.at(kLake), lakes.at(other_));
}

TEST_F(LakeLevelsTest, TheShoreIsHigherThanTheLake) {
    const auto plan = PlanFile::read(PlanFile::write(plan_));
    const LakeLevels lakes{plan};
    const auto dry = plan_.rings.cells() - 1;
    ASSERT_EQ(lakes.at(dry), 0.0);
    const auto shore = [&](double share) {
        return lakes.shore({kLake, dry, dry, dry}, {share, 1.0 - share, 0.0, 0.0}, 50.0);
    };
    // Low land beside it would let it run out.
    auto highest = 0.0;
    for (auto share = 0.0; share <= 1.0; share += 0.001) {
        const auto [level, ground] = shore(share);
        EXPECT_TRUE(level == 0.0 || level == lakes.at(kLake));
        highest = std::max(highest, ground);
    }
    EXPECT_GT(highest, lakes.at(kLake) + 0.5);
    EXPECT_EQ(shore(0.0).ground, 50.0);
    EXPECT_EQ(shore(1.0).ground, 50.0);
}

}  // namespace
}  // namespace vw::nature
