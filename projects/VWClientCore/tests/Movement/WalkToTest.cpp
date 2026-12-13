#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Movement/WalkTo.hpp>
#include <VWClientCore/Movement/Walker.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace vw::client {
namespace {

constexpr float kFrameSeconds = 1.0F / 90.0F;
constexpr PlayerId kGrace{2};

/// Level, with deep water beyond 20 m towards -z.
class Shore : public IGround<Shore> {
    friend IGround<Shore>;

    [[nodiscard]] GroundPoint do_at(float, float z) const { return {z < -20.0F ? -9.0F : 1.0F, 0, 0}; }
    [[nodiscard]] float do_sea_level() const { return 0.0F; }
};

/// Somebody who stands still in their real room.
class WalkToTest : public testing::Test {
protected:
    void look_at(float x, float z) {
        passes_ = {x, z};
        begin({.yaw = std::atan2(-x, -z), .place = {{x, z}}});
    }
    void begin(const WalkGoal& goal, bool runs = false) { walk_to_.begin(goal, here(), runs); }
    void turn_head(float degrees) { in_room_.yaw = body::degrees(degrees); }

    [[nodiscard]] PlayerStance here() const { return walker_.room().to_world(in_room_); }
    [[nodiscard]] float speed() const { return walker_.metres_per_second(); }

    void walk(float seconds) {
        for (auto left = seconds; left > 0.0F; left -= kFrameSeconds) {
            walker_.step(walk_to_.update(here(), people_, kFrameSeconds), in_room_, kFrameSeconds);
            walk_to_.notice_speed(speed(), kFrameSeconds);
            fastest_ = std::max(fastest_, speed());
            closest_ = std::min(closest_, std::hypot(here().x - passes_.x, here().z - passes_.z));
        }
    }

    Shore shore_;
    Walker<Shore> walker_{shore_};
    WalkTo walk_to_;
    PlayerStance in_room_;
    std::vector<AvatarPose> people_;
    float fastest_ = 0.0F;
    /// How close they came to a place.
    WalkGoal::Place passes_;
    float closest_ = 1000.0F;
};

TEST_F(WalkToTest, GoesWhereTheEyesWereAndOnWhereTheHeadFaces) {
    look_at(-3.0F, -8.0F);
    EXPECT_TRUE(walk_to_.destination());
    walk(8.0F);
    EXPECT_LT(closest_, 0.5F);
    EXPECT_FALSE(walk_to_.destination());
    EXPECT_NEAR(here().x, -3.0F, 0.5F);
    EXPECT_LT(here().z, -12.0F);
    EXPECT_NEAR(speed(), Pace{}.walk, 0.001F);
    EXPECT_LE(fastest_, Pace{}.walk + 0.001F);
}

TEST_F(WalkToTest, ANearPlaceNeverEndsTheWalkAndTheHeadSteers) {
    for (const auto metres : {0.4F, 1.0F, 2.0F, 3.0F, 4.0F}) {
        walker_.put_at(in_room_, 0, 0);
        look_at(0, -metres);
        walk(3.0F);
        EXPECT_LT(here().z, -4.5F) << metres;
    }
    turn_head(25.0F);
    walk(3.0F);
    EXPECT_LT(here().x, -1.5F) << "a small turn bends the way";
}

TEST_F(WalkToTest, TheHeadMayFollowTheEyesWithoutChangingTheWay) {
    look_at(-8.0F, -8.0F);
    for (int degrees = 0; degrees < 45; ++degrees) {
        turn_head(static_cast<float>(degrees));
        walk(0.02F);
    }
    walk(8.0F);
    EXPECT_LT(closest_, 0.2F);
}

TEST_F(WalkToTest, TurningTheHeadBendsTheWayAndTurningBackReturnsToTheGoal) {
    look_at(0, -15.0F);
    walk(1.0F);
    turn_head(25.0F);
    walk(1.0F);
    EXPECT_LT(here().x, -0.2F);
    EXPECT_TRUE(walk_to_.destination());
    turn_head(0.0F);
    walk(10.0F);
    EXPECT_LT(closest_, 0.2F);
}

TEST_F(WalkToTest, TurningTheHeadClearlyAwayLeavesTheGoal) {
    look_at(0, -15.0F);
    walk(1.0F);
    turn_head(90.0F);
    walk(4.0F);
    EXPECT_FALSE(walk_to_.destination());
    const auto before = here();
    walk(1.0F);
    EXPECT_NEAR(here().x - before.x, -Pace{}.walk, 0.05F) << "where the head faces";
    EXPECT_NEAR(here().z, before.z, 0.05F);
}

TEST_F(WalkToTest, StopsBesideAPersonAndGoesOnWhenTheyDo) {
    people_.push_back({.player = kGrace, .offset = {0, 0, -8.0F}});
    begin({.place = {{0, -8.0F}}, .player = kGrace});
    walk(8.0F);
    EXPECT_NEAR(here().z, -8.0F + WalkTo::kBesideMetres, 0.15F);
    people_.front().offset = {0, 0, -8.5F};
    walk(1.0F);
    EXPECT_NEAR(here().z, -8.0F + WalkTo::kBesideMetres, 0.15F) << "half a step is not worth it";

    people_.front().offset = {6.0F, 0, -8.5F};
    turn_head(-60.0F);
    walk(6.0F);
    EXPECT_NEAR(std::hypot(here().x - 6.0F, here().z + 8.5F), WalkTo::kBesideMetres, 0.15F);
}

TEST_F(WalkToTest, GoesOnWhereTheHeadFacesWhenThePersonLeavesTheWorld) {
    people_.push_back({.player = kGrace, .offset = {0, 0, -15.0F}});
    begin({.place = {{0, -15.0F}}, .player = kGrace});
    walk(1.0F);
    people_.clear();
    walk(1.0F);
    EXPECT_FALSE(walk_to_.destination());
    EXPECT_NEAR(speed(), Pace{}.walk, 0.001F);
}

TEST_F(WalkToTest, WalksToTheHorizonAndThenWhereTheHeadFaces) {
    begin({.yaw = body::degrees(20.0F)});
    EXPECT_FALSE(walk_to_.destination());
    walk(0.5F);
    EXPECT_NEAR(std::atan2(-here().x, -here().z), body::degrees(20.0F), 0.15F);
    turn_head(90.0F);
    walk(3.0F);
    const auto before = here();
    walk(1.0F);
    EXPECT_NEAR(here().x - before.x, -Pace{}.walk, 0.05F);
}

TEST_F(WalkToTest, StandsAtDeepWaterAndGoesOnElsewhere) {
    look_at(0, -60.0F);
    walk(20.0F);
    EXPECT_NEAR(here().z, -20.0F, 0.3F);
    EXPECT_FALSE(walk_to_.destination());
    turn_head(120.0F);
    walk(3.0F);
    EXPECT_GT(here().z, -19.0F);
}

TEST_F(WalkToTest, RunsToAPersonAndArrivesWalking) {
    walker_.set_pace(Pace::of(WalkingSpeed::Normal, true));
    people_.push_back({.player = kGrace, .offset = {0, 0, -18.0F}});
    begin({.place = {{0, -18.0F}}, .player = kGrace}, true);
    walk(3.0F);
    EXPECT_GT(fastest_, 1.5F * Pace{}.walk);
    walk(6.0F);
    EXPECT_NEAR(here().z, -18.0F + WalkTo::kBesideMetres, 0.2F);
}

}  // namespace
}  // namespace vw::client
