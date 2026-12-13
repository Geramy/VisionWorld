#include <VWClientCore/Ownership/OutlineWalk.hpp>

#include "../World/Cities.hpp"

#include <VWClientCore/Movement/IGround.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

/// Climbs towards +x from 10 m below the sea, and ends at x = 101.
class Slope : public IGround<Slope> {
public:
    Slope() = default;

private:
    friend IGround<Slope>;

    [[nodiscard]] GroundPoint do_at(float x, float) const {
        return {.height = x / 2 - 10.01F, .is_known = x <= 101};
    }
    [[nodiscard]] float do_sea_level() const { return 0.0F; }
};

const Slope kSlope;
const wire::WorldPosition kOrigin = kCities.place(5, 7, {24.0F, 0.0F, 0.0F});

TEST(OutlineWalkTest, FollowsTheHillsInSmallSteps) {
    const std::vector<AreaOutline::Line> lines{{{32, 16}, {64, 16}}};
    const auto steps = OutlineWalk::of(lines, kCities.at(5, 7), kSlope, Scene{kOrigin});
    ASSERT_EQ(steps.size(), 5U) << "the sea ends at x = 20";
    EXPECT_NEAR(steps.front().from.x(), 20.0F, 0.01F);
    EXPECT_NEAR(steps.front().from.y(), 0.0F, 0.02F);
    EXPECT_NEAR(steps.front().from.z(), 16.0F, 0.01F);
    EXPECT_NEAR(steps.back().to.x(), 40.0F, 0.01F);
    EXPECT_NEAR(steps.back().to.y(), 10.0F, 0.02F);
    for (std::size_t i = 1; i < steps.size(); ++i) {
        EXPECT_EQ(steps[i].from.x(), steps[i - 1].to.x());
    }
}

TEST(OutlineWalkTest, EndsWhereNoLandHasArrived) {
    const std::vector<AreaOutline::Line> lines{{{112, 0}, {160, 0}}};
    EXPECT_EQ(OutlineWalk::of(lines, kCities.at(5, 7), kSlope, Scene{kOrigin}).size(), 3U);
    EXPECT_TRUE(OutlineWalk::of(lines, kCities.at(6, 7), kSlope, Scene{kOrigin}).empty());
}

}  // namespace
}  // namespace vw::client
