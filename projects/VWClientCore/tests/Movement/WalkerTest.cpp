#include <VWClientCore/Movement/Walker.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr float kFrameSeconds = 1.0F / 90.0F;
constexpr WalkInput kRunForwards{.forward = 1.0F};

/// Flat at the start. Beyond 10 m it climbs or falls at a fixed rate towards -z.
class SlopingGround : public IGround<SlopingGround> {
public:
    explicit SlopingGround(float slope, float sea_level = -100.0F)
        : slope_(slope), sea_level_(sea_level) {}

private:
    friend IGround<SlopingGround>;

    [[nodiscard]] GroundPoint do_at(float, float z) const {
        constexpr float kFlatMetres = 10.0F;
        const auto past = -z - kFlatMetres;
        return past > 0.0F ? GroundPoint{past * slope_, 0.0F, -slope_} : GroundPoint{};
    }
    [[nodiscard]] float do_sea_level() const { return sea_level_; }

    float slope_;
    float sea_level_;
};

class WalkerTest : public testing::Test {
protected:
    static constexpr PlayerStance kInRoom{0.5F, 0.0F, 0.0F};

    static PlayerStance walk(Walker<SlopingGround>& walker, const WalkInput& input,
                             float seconds) {
        for (auto left = seconds; left > 0.0F; left -= kFrameSeconds) {
            walker.step(input, kInRoom, kFrameSeconds);
        }
        return walker.room().to_world(kInRoom);
    }
};

TEST_F(WalkerTest, SpeedsUpAndSlowsDownGradually) {
    const SlopingGround flat{0.0F};
    Walker walker{flat};
    auto last = 0.0F;
    for (int frame = 0; frame < 180; ++frame) {
        // Stops halfway.
        walker.step(frame < 120 ? kRunForwards : WalkInput{}, kInRoom, kFrameSeconds);
        const auto speed = walker.metres_per_second();
        EXPECT_LE(std::abs(speed - last),
                  Walker<SlopingGround>::kSlowDownPerSecond * kFrameSeconds + 1e-3F);
        if (frame == 119) {
            EXPECT_NEAR(speed, Walker<SlopingGround>::kRunMetresPerSecond, 0.01F);
        }
        last = speed;
    }
    EXPECT_FLOAT_EQ(last, 0.0F);
}

TEST_F(WalkerTest, HalfAPushIsAStroll) {
    const SlopingGround flat{0.0F};
    Walker walker{flat};
    walk(walker, {.forward = 0.5F}, 2.0F);
    EXPECT_NEAR(walker.metres_per_second(), 1.25F, 0.01F);
}

TEST_F(WalkerTest, TurnsOnTheSpotAndWalksWhereTheHeadFaces) {
    const SlopingGround flat{0.0F};
    Walker walker{flat};
    walker.step({.turns_right = 3}, kInRoom, kFrameSeconds);
    const auto turned = walker.room().to_world(kInRoom);
    EXPECT_NEAR(turned.x, kInRoom.x, 1e-4F);
    EXPECT_NEAR(turned.yaw, -std::numbers::pi_v<float> / 2, 1e-4F);

    const auto after = walk(walker, kRunForwards, 2.0F);
    EXPECT_GT(after.x, 5.0F);
    EXPECT_NEAR(after.z, 0.0F, 1e-3F);

    // Turning on the move bends the way they go at once.
    walker.step({.forward = 1.0F, .turns_right = -3}, kInRoom, kFrameSeconds);
    EXPECT_LT(walk(walker, kRunForwards, 1.0F).z, -4.0F);
}

TEST_F(WalkerTest, FollowsTheGroundUpAGentleSlope) {
    const SlopingGround hill{0.5F};
    Walker walker{hill};
    const auto place = walk(walker, kRunForwards, 6.0F);
    EXPECT_LT(place.z, -20.0F);
    EXPECT_NEAR(walker.room().height(), hill.at(place.x, place.z).height, 0.25F);
    // 5 m/s along the slope is less across the map.
    EXPECT_NEAR(walker.metres_per_second(), 5.0F, 0.01F);
}

TEST_F(WalkerTest, StopsAtACliffAndSlidesAlongIt) {
    const SlopingGround cliff{2.0F};
    Walker walker{cliff};
    const auto stopped = walk(walker, kRunForwards, 5.0F);
    EXPECT_NEAR(stopped.z, -10.0F, 0.1F);
    EXPECT_NEAR(walker.metres_per_second(), 0.0F, 0.1F);

    const auto slid = walk(walker, {.right = 0.7F, .forward = 0.7F}, 3.0F);
    EXPECT_GT(slid.x, 5.0F);
    EXPECT_NEAR(slid.z, -10.0F, 0.1F);

    const auto left = walk(walker, {.forward = -1.0F}, 3.0F);
    EXPECT_GT(left.z, 0.0F);
}

TEST_F(WalkerTest, WadesButDoesNotGoIntoDeepWater) {
    constexpr float kSeaLevel = -1.0F;
    const SlopingGround shore{-0.2F, kSeaLevel};
    Walker walker{shore};
    const auto place = walk(walker, kRunForwards, 8.0F);
    // A fall of 2 m puts the water at 1 m, which is 10 m down this slope.
    EXPECT_NEAR(place.z, -20.0F, 0.1F);
    EXPECT_GE(walker.room().height(), kSeaLevel - Footing<SlopingGround>::kMaxWaterMetres);
    EXPECT_GT(walk(walker, {.forward = -1.0F}, 2.0F).z, -15.0F);
}

TEST_F(WalkerTest, GoesWhereTheServerSays) {
    const SlopingGround hill{0.5F};
    Walker walker{hill};
    walk(walker, kRunForwards, 2.0F);
    walker.put_at(kInRoom, 3.0F, -30.0F);
    walker.step({}, kInRoom, kFrameSeconds);
    const auto place = walker.room().to_world(kInRoom);
    EXPECT_NEAR(place.x, 3.0F, 1e-3F);
    EXPECT_NEAR(place.z, -30.0F, 1e-3F);
    EXPECT_NEAR(walker.room().height(), 10.0F, 1e-3F);
}

}  // namespace
}  // namespace vw::client
