#include <VWClientCore/Movement/GoalMark.hpp>
#include <VWClientCore/Movement/IGround.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

/// Climbs towards +x out of the sea.
class Beach : public IGround<Beach> {
    friend IGround<Beach>;

    [[nodiscard]] GroundPoint do_at(float x, float) const { return {x, 1.0F, 0}; }
    [[nodiscard]] float do_sea_level() const { return 0.0F; }
};

/// A lake in the mountains.
class Lake : public IGround<Lake> {
    friend IGround<Lake>;

    [[nodiscard]] GroundPoint do_at(float, float) const { return {38.0F, 0, 0}; }
    [[nodiscard]] float do_sea_level() const { return 0.0F; }
    [[nodiscard]] float do_water_at(float, float) const { return 40.0F; }
};

class GoalMarkTest : public testing::Test {
protected:
    Beach beach_;
    Lake lake_;
    GoalMark mark_;
};

TEST_F(GoalMarkTest, LiesOnTheGroundAroundTheGoalAndNeverUnderWater) {
    EXPECT_FALSE(mark_.at(std::nullopt, beach_));
    const auto ring = mark_.at(WalkGoal::Place{0.0F, 7.0F}, beach_);
    ASSERT_TRUE(ring);
    EXPECT_EQ(ring->size(), static_cast<std::size_t>(GoalMark::kSteps));
    for (const auto& [from, to] : *ring) {
        EXPECT_NEAR(std::hypot(from.x(), from.z() - 7.0F), GoalMark::kMetres, 0.001F);
        EXPECT_FLOAT_EQ(from.y(), std::max(from.x(), 0.0F));
    }
}

TEST_F(GoalMarkTest, FloatsOnALake) {
    const auto ring = mark_.at(WalkGoal::Place{0.0F, 0.0F}, lake_);
    ASSERT_TRUE(ring);
    EXPECT_FLOAT_EQ(ring->front().from.y(), 40.0F);
}

TEST_F(GoalMarkTest, FollowsInStepsAndGoesWithTheGoal) {
    const auto ring = mark_.at(WalkGoal::Place{0.0F, 0.0F}, beach_);
    EXPECT_EQ(mark_.at(WalkGoal::Place{0.1F, 0.0F}, beach_), ring);
    EXPECT_NE(mark_.at(WalkGoal::Place{0.4F, 0.0F}, beach_), ring);
    EXPECT_FALSE(mark_.at(std::nullopt, beach_));
}

}  // namespace
}  // namespace vw::client
