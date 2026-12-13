#include <VWClientCore/Movement/Walker.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

constexpr float kFrameSeconds = 1.0F / 90.0F;
constexpr WalkInput kForwards{.forward = 1.0F};
constexpr Pace kQuick{5.0F, 5.0F};

/// Level at the start. Beyond 10 m the land climbs or falls at a fixed rate towards -z.
class Shore : public IGround<Shore> {
public:
    Shore(float slope, float water) : slope_(slope), water_(water) {}

private:
    friend IGround<Shore>;

    [[nodiscard]] GroundPoint do_at(float, float z) const {
        const auto past = -z - 10.0F;
        return past > 0.0F ? GroundPoint{past * slope_, 0.0F, -slope_} : GroundPoint{};
    }
    [[nodiscard]] float do_sea_level() const { return water_; }

    float slope_;
    float water_;
};

class SwimTest : public testing::Test {
protected:
    static constexpr PlayerStance kInRoom{0.5F, 0.0F, 0.0F};

    static PlayerStance walk(Walker<Shore>& walker, const WalkInput& input, float seconds) {
        for (auto left = seconds; left > 0.0F; left -= kFrameSeconds) {
            walker.step(input, kInRoom, kFrameSeconds);
        }
        return walker.room().to_world(kInRoom);
    }
};

TEST_F(SwimTest, WadesAndThenSwims) {
    constexpr float kSeaLevel = -1.0F;
    const Shore shore{-0.2F, kSeaLevel};
    Walker walker{shore};
    EXPECT_FALSE(walker.is_swimming());
    auto last = walker.view_height();
    auto fastest = 0.0F;
    for (int frame = 0; frame < 40 * 90; ++frame) {
        walker.step(kForwards, kInRoom, kFrameSeconds);
        fastest = std::max(fastest, std::abs(walker.view_height() - last) / kFrameSeconds);
        last = walker.view_height();
    }
    const auto place = walker.room().to_world(kInRoom);
    // A fall of 2 m puts the water at 1 m, which is 10 m down this slope.
    EXPECT_LT(place.z, -40.0F);
    EXPECT_TRUE(walker.is_swimming());
    EXPECT_FLOAT_EQ(walker.room().height(), kSeaLevel - kSwimmersDepthMetres);
    EXPECT_NEAR(walker.metres_per_second(), 0.6F * Pace::kNormalWalk, 0.01F);
    EXPECT_LT(fastest, 0.6F) << "the view sinks no faster than on the slope";

    walker.step({.jump = {.jumps = true}}, kInRoom, kFrameSeconds);
    EXPECT_FLOAT_EQ(walker.metres_up(), 0.0F);

    walker.set_pace(kQuick);
    EXPECT_GT(walk(walker, {.forward = -1.0F}, 20.0F).z, -15.0F);
    EXPECT_FALSE(walker.is_swimming());
}

TEST_F(SwimTest, DivesWhereTheyLookAndRisesAgain) {
    constexpr float kSeaLevel = 8.0F;
    const Shore lake{0.0F, kSeaLevel};
    Walker walker{lake};
    const WalkInput down{.forward = 1.0F, .look_up = -0.8F};
    const auto surface = kSeaLevel - kSwimmersDepthMetres;
    walk(walker, {.look_up = -0.8F}, 1.0F);
    EXPECT_FLOAT_EQ(walker.room().height(), surface) << "only looking down is not diving";

    auto last = walker.view_height();
    auto change = 0.0F;
    auto before = 0.0F;
    for (int frame = 0; frame < 4 * 90; ++frame) {
        walker.step(down, kInRoom, kFrameSeconds);
        const auto speed = (walker.view_height() - last) / kFrameSeconds;
        change = std::max(change, std::abs(speed - before) / kFrameSeconds);
        before = speed;
        last = walker.view_height();
    }
    const auto after_dive = walker.room().height();
    EXPECT_NEAR(after_dive, surface - 4.0F * 0.6F * 1.8F * std::sin(0.8F), 0.3F);
    EXPECT_FLOAT_EQ(walker.metres_above_land(), after_dive - surface);
    EXPECT_NEAR(walker.metres_per_second(), 0.6F * 1.8F * std::cos(0.8F), 0.02F);
    EXPECT_LT(change, 3.0F) << "softly";

    walk(walker, down, 20.0F);
    EXPECT_FLOAT_EQ(walker.room().height(), 0.0F) << "on the bottom";
    walk(walker, {}, 10.0F);
    EXPECT_NEAR(walker.room().height(), 3.0F, 0.2F) << "rises 30 cm a second";
    walk(walker, {.forward = 1.0F, .look_up = 1.0F}, 10.0F);
    EXPECT_FLOAT_EQ(walker.room().height(), surface);
    EXPECT_FLOAT_EQ(walker.metres_above_land(), 0.0F);
}

/// A pool with walls that nobody could climb on land, with its edge under the water.
TEST_F(SwimTest, LeavesDeepWaterOverASteepBottom) {
    constexpr float kSeaLevel = 60.0F;
    const Shore wall{2.0F, kSeaLevel};
    Walker walker{wall};
    walker.set_pace(kQuick);
    const auto place = walk(walker, kForwards, 30.0F);
    EXPECT_NEAR(wall.at(place.x, place.z).height, kSeaLevel - kSwimmersDepthMetres, 0.2F);
}

}  // namespace
}  // namespace vw::client
