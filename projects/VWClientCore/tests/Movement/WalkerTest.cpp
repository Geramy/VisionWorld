#include <VWClientCore/Movement/Walker.hpp>

#include <gtest/gtest.h>

#include <numbers>

namespace vw::client {
namespace {

constexpr float kFrameSeconds = 1.0F / 90.0F;
constexpr WalkInput kForwards{.forward = 1.0F};
/// Covers ground quickly.
constexpr Pace kQuick{5.0F, 5.0F};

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
        walker.step(frame < 120 ? kForwards : WalkInput{}, kInRoom, kFrameSeconds);
        const auto speed = walker.metres_per_second();
        EXPECT_LE(std::abs(speed - last),
                  Walker<SlopingGround>::kSlowDownPerSecond * kFrameSeconds + 1e-3F);
        if (frame == 119) {
            EXPECT_NEAR(speed, Pace{}.walk, 0.01F);
        }
        last = speed;
    }
    EXPECT_FLOAT_EQ(last, 0.0F);
}

TEST_F(WalkerTest, ScreenControllerStopsInAQuarterOfTheTime) {
    const SlopingGround flat{0.0F};
    for (const auto speed : {WalkingSpeed::Slow, WalkingSpeed::Normal, WalkingSpeed::Fast}) {
        for (const int frames_per_second : {30, 60}) {
            const float seconds = 1.0F / static_cast<float>(frames_per_second);
            Walker ordinary{flat};
            Walker controller{flat};
            const auto pace = Pace::of(speed, true);
            ordinary.set_pace(pace);
            controller.set_pace(pace);
            for (int frame = 0; frame < frames_per_second * 3; ++frame) {
                ordinary.step({.forward = 1, .run = 1}, kInRoom, seconds);
                controller.step({.forward = 1, .run = 1, .uses_screen_controller = true},
                                kInRoom, seconds);
                EXPECT_FLOAT_EQ(ordinary.metres_per_second(), controller.metres_per_second());
            }
            ASSERT_NEAR(ordinary.metres_per_second(), pace.run, 0.001F);
            const auto stop = [&](auto& walker, WalkInput release) {
                int frames = 0;
                while (walker.metres_per_second() > 0.0F && frames < frames_per_second * 2) {
                    walker.step(release, kInRoom, seconds);
                    ++frames;
                }
                EXPECT_FLOAT_EQ(walker.metres_per_second(), 0);
                return frames;
            };
            const auto before = stop(ordinary, {});
            const auto after = stop(controller, {.uses_screen_controller = true});
            EXPECT_NEAR(after, before / 4.0, 1.0) << pace.run << " m/s at " << frames_per_second << " FPS";
        }
    }
}

TEST_F(WalkerTest, NobodyGoesFasterThanPeopleWalkUnlessTheyWantTo) {
    const SlopingGround flat{0.0F};
    const auto speed_at = [&](const Pace& pace, const WalkInput& input, float scale = 1.0F) {
        Walker walker{flat};
        walker.set_pace(pace);
        walker.set_scale(scale);
        walk(walker, input, 4.0F);
        return walker.metres_per_second();
    };
    const auto calm = Pace::of(WalkingSpeed::Normal, false);
    EXPECT_NEAR(speed_at(calm, {.forward = 0.5F}), 0.9F, 0.01F);
    EXPECT_NEAR(speed_at(calm, {.forward = 1.0F, .run = 1.0F}), 1.8F, 0.01F);

    const auto runner = Pace::of(WalkingSpeed::Normal, true);
    EXPECT_NEAR(speed_at(runner, {.forward = 1.0F}), 1.8F, 0.01F);
    EXPECT_NEAR(speed_at(runner, {.forward = -1.0F, .run = 1.0F}), 3.6F, 0.01F);

    EXPECT_NEAR(speed_at(calm, {.forward = 1.0F}, 3.0F), 5.4F, 0.03F);
    EXPECT_LT(Pace::of(WalkingSpeed::Slow, false).walk, calm.walk);
    EXPECT_GT(Pace::of(WalkingSpeed::Fast, false).walk, calm.walk);
}

TEST_F(WalkerTest, TurnsOnTheSpotAndWalksWhereTheHeadFaces) {
    const SlopingGround flat{0.0F};
    Walker walker{flat};
    walker.set_pace(kQuick);
    constexpr auto kRightAnglePerFrame = std::numbers::pi_v<float> / (2.0F * kFrameSeconds);
    walker.step({.yaw_speed_right = kRightAnglePerFrame}, kInRoom, kFrameSeconds);
    const auto turned = walker.room().to_world(kInRoom);
    EXPECT_NEAR(turned.x, kInRoom.x, 1e-4F);
    EXPECT_NEAR(turned.yaw, -std::numbers::pi_v<float> / 2, 1e-4F);

    const auto after = walk(walker, kForwards, 2.0F);
    EXPECT_GT(after.x, 5.0F);
    EXPECT_NEAR(after.z, 0.0F, 1e-3F);

    // Turning on the move bends the way they go at once.
    walker.step({.forward = 1.0F, .yaw_speed_right = -kRightAnglePerFrame}, kInRoom, kFrameSeconds);
    EXPECT_LT(walk(walker, kForwards, 1.0F).z, -4.0F);
}

TEST_F(WalkerTest, FollowsTheGroundUpAGentleSlope) {
    const SlopingGround hill{0.5F};
    Walker walker{hill};
    walker.set_pace(kQuick);
    const auto place = walk(walker, kForwards, 6.0F);
    EXPECT_LT(place.z, -20.0F);
    EXPECT_NEAR(walker.room().height(), hill.at(place.x, place.z).height, 0.4F);
    // 5 m/s along the slope is less across the map.
    EXPECT_NEAR(walker.metres_per_second(), 5.0F, 0.01F);
}

TEST_F(WalkerTest, StopsAtACliffAndSlidesAlongIt) {
    const SlopingGround cliff{2.0F};
    Walker walker{cliff};
    walker.set_pace(kQuick);
    const auto stopped = walk(walker, kForwards, 5.0F);
    EXPECT_NEAR(stopped.z, -10.0F, 0.1F);
    EXPECT_NEAR(walker.metres_per_second(), 0.0F, 0.1F);

    const auto slid = walk(walker, {.right = 0.7F, .forward = 0.7F}, 3.0F);
    EXPECT_GT(slid.x, 5.0F);
    EXPECT_NEAR(slid.z, -10.0F, 0.1F);

    const auto left = walk(walker, {.forward = -1.0F}, 4.0F);
    EXPECT_GT(left.z, 0.0F);
}

TEST_F(WalkerTest, WadesButDoesNotGoIntoDeepWater) {
    constexpr float kSeaLevel = -1.0F;
    const SlopingGround shore{-0.2F, kSeaLevel};
    Walker walker{shore};
    walker.set_pace(kQuick);
    const auto place = walk(walker, kForwards, 8.0F);
    // A fall of 2 m puts the water at 1 m, which is 10 m down this slope.
    EXPECT_NEAR(place.z, -20.0F, 0.1F);
    EXPECT_GE(walker.room().height(), kSeaLevel - kSwimmersDepthMetres);
    EXPECT_GT(walk(walker, {.forward = -1.0F}, 3.0F).z, -15.0F);
}

/// Flat land that ends 10 m ahead.
class UnfinishedGround : public IGround<UnfinishedGround> {
public:
    UnfinishedGround() = default;

private:
    friend IGround<UnfinishedGround>;

    [[nodiscard]] GroundPoint do_at(float, float z) const {
        return {.height = 2.0F, .is_known = z > -10.0F};
    }
    [[nodiscard]] float do_sea_level() const { return -100.0F; }
};

TEST_F(WalkerTest, StaysOffLandThatHasNotArrivedAndNeverFalls) {
    const UnfinishedGround ground;
    Walker walker{ground};
    walker.set_pace(kQuick);
    for (int frame = 0; frame < 500; ++frame) {
        walker.step(kForwards, kInRoom, kFrameSeconds);
    }
    EXPECT_NEAR(walker.room().to_world(kInRoom).z, -10.0F, 0.1F);
    EXPECT_FLOAT_EQ(walker.room().height(), 2.0F);

    // Their own feet can take them further, and they can walk back.
    const PlayerStance beyond{0.5F, -3.0F, 0.0F};
    walker.step({}, beyond, kFrameSeconds);
    EXPECT_FLOAT_EQ(walker.room().height(), 2.0F);
    for (int frame = 0; frame < 200; ++frame) {
        walker.step({.forward = -1.0F}, beyond, kFrameSeconds);
    }
    EXPECT_NEAR(walker.room().to_world(beyond).z, -13.0F, 0.01F);
}

TEST_F(WalkerTest, GoesWhereTheServerSays) {
    const SlopingGround hill{0.5F};
    Walker walker{hill};
    walker.set_pace(kQuick);
    walk(walker, kForwards, 2.0F);
    walker.put_at(kInRoom, 3.0F, -30.0F);
    walker.step({}, kInRoom, kFrameSeconds);
    const auto place = walker.room().to_world(kInRoom);
    EXPECT_NEAR(place.x, 3.0F, 1e-3F);
    EXPECT_NEAR(place.z, -30.0F, 1e-3F);
    EXPECT_NEAR(walker.room().height(), 10.0F, 1e-3F);
}

TEST_F(WalkerTest, SaysWhichWayItWalks) {
    const SlopingGround flat{0.0F};
    Walker walker{flat};
    EXPECT_FALSE(walker.walks_towards());
    const auto place = walk(walker, kForwards, 1.0F);
    ASSERT_TRUE(walker.walks_towards());
    EXPECT_NEAR(std::cos(*walker.walks_towards() - place.yaw), 1.0F, 1e-3F);
    walk(walker, {.right = 1.0F}, 3.0F);
    EXPECT_NEAR(std::cos(*walker.walks_towards() - place.yaw + std::numbers::pi_v<float> / 2), 1.0F, 1e-3F);
}

}  // namespace
}  // namespace vw::client
