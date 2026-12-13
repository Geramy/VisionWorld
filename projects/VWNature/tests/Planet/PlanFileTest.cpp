#include "SmallPlan.hpp"

#include <VWNature/Planet/PlanFile.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace vw::nature {
namespace {

TEST(PlanFileTest, GivesThePlanBack) {
    const auto plan = SmallPlan::make();
    const auto back = PlanFile::read(PlanFile::write(plan));
    EXPECT_EQ(back.seed, plan.seed);
    ASSERT_EQ(back.rings.cells(), plan.rings.cells());
    for (std::uint32_t cell = 0; cell < plan.rings.cells(); ++cell) {
        const auto height = plan.height[cell];
        EXPECT_EQ(back.height[cell] > 0.0F, height > 0.0F);
        EXPECT_NEAR(back.height[cell], height, height > 64.0F ? 0.51F : height > 0.0F ? 0.2F : 4.5F);
        EXPECT_NEAR(back.warmth[cell], plan.warmth[cell], 0.26F);
        EXPECT_NEAR(back.rain[cell], plan.rain[cell], 0.02F + 0.05F * plan.rain[cell]);
        EXPECT_EQ(back.lake[cell], plan.lake[cell]);
    }
    ASSERT_EQ(back.rivers.size(), plan.rivers.size());
    for (std::size_t i = 0; i < plan.rivers.size(); ++i) {
        EXPECT_EQ(back.rivers[i].from, plan.rivers[i].from);
        EXPECT_EQ(back.rivers[i].to, plan.rivers[i].to);
        EXPECT_NEAR(back.rivers[i].water, plan.rivers[i].water, 0.05F * plan.rivers[i].water);
    }
    ASSERT_EQ(back.arms.size(), 1U);
    EXPECT_EQ(back.arms[0].to, plan.arms[0].to);
    EXPECT_EQ(back.arms[0].to_metres, plan.arms[0].to_metres);
}

TEST(PlanFileTest, GivesTheSameBytesAgain) {
    const auto bytes = PlanFile::write(SmallPlan::make());
    EXPECT_EQ(PlanFile::write(PlanFile::read(bytes)), bytes);
}

TEST(PlanFileTest, TellsPlansApart) {
    auto plan = SmallPlan::make();
    const auto mark = PlanFile::mark(PlanFile::write(plan));
    EXPECT_EQ(mark.recipe, PlanFile::kRecipe);
    plan.height[100] += 300.0F;
    EXPECT_NE(PlanFile::mark(PlanFile::write(plan)), mark);
}

TEST(PlanFileTest, RefusesWhatIsNoPlan) {
    EXPECT_THROW(static_cast<void>(PlanFile::read({})), std::runtime_error);
    const auto bytes = PlanFile::write(SmallPlan::make());
    for (const std::size_t place : {std::size_t{0}, std::size_t{9}, std::size_t{13}, std::size_t{30}, bytes.size() / 2}) {
        auto damaged = bytes;
        damaged[place] ^= std::byte{0x40};
        EXPECT_THROW(static_cast<void>(PlanFile::read(damaged)), std::runtime_error) << place;
    }
    EXPECT_THROW(static_cast<void>(PlanFile::read(std::span{bytes}.first(bytes.size() - 1))),
                 std::runtime_error);
}

}  // namespace
}  // namespace vw::nature
