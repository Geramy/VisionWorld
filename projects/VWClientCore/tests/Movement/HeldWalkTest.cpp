#include <VWClientCore/Movement/HeldWalk.hpp>
#include <VWClientCore/Movement/Walker.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

constexpr float kFrameSeconds = 1.0F / 90.0F;

class Plain : public IGround<Plain> {
    friend IGround<Plain>;

    [[nodiscard]] GroundPoint do_at(float, float) const { return {1.0F, 0, 0}; }
    [[nodiscard]] float do_sea_level() const { return 0.0F; }
};

/// Somebody who pinches and lets go, with their eyes on a place far ahead.
class HeldWalkTest : public testing::Test {
protected:
    HeldWalkTest() { walker_.set_pace(Pace::of(WalkingSpeed::Normal, true)); }

    void hold(float seconds, PinchUse use = PinchUse::Moves) {
        hand_ = Pinch{.number = ++count_, .use = use};
        go_on(seconds);
    }
    void let_go(float seconds) {
        hand_.reset();
        go_on(seconds);
    }
    void go_on(float seconds) {
        slowest_ = fastest_ = speed();
        for (auto left = seconds; left > 0.0F; left -= kFrameSeconds) {
            if (hand_) {
                // It rests and drifts.
                hand_->y -= 0.05F * kFrameSeconds;
            }
            const auto aim = [&](const Pinch&) { return goal_; };
            walker_.step(held_walk_.update(hand_, walker_.room().to_world({}), {}, kFrameSeconds, aim),
                         {}, kFrameSeconds);
            slowest_ = std::min(slowest_, speed());
            fastest_ = std::max(fastest_, speed());
        }
    }

    [[nodiscard]] float speed() const { return walker_.metres_per_second(); }
    [[nodiscard]] float metres() const { return -walker_.room().to_world({}).z; }

    Plain plain_;
    Walker<Plain> walker_{plain_};
    HeldWalk held_walk_;
    std::optional<WalkGoal> goal_ = WalkGoal{.place = {{0, -300.0F}}};
    std::optional<Pinch> hand_;
    std::uint32_t count_ = 0;
    float slowest_ = 0.0F;
    float fastest_ = 0.0F;
};

TEST_F(HeldWalkTest, WalksWhileThePinchIsHeldAndStopsSoftly) {
    hold(3.0F);
    EXPECT_NEAR(speed(), Pace{}.walk, 0.001F);
    const auto there = metres();
    let_go(HeldWalk::kStopSeconds / 2);
    EXPECT_GT(speed(), 0.0F);
    let_go(1.0F);
    EXPECT_EQ(speed(), 0.0F);
    EXPECT_LT(metres() - there, 0.9F);
    EXPECT_FALSE(held_walk_.is_on());
}

TEST_F(HeldWalkTest, IsSoonAtAnEasyPace) {
    hold(0.4F);
    EXPECT_GT(speed(), 1.0F);
}

TEST_F(HeldWalkTest, AQuickPinchStartsNoStep) {
    hold(HeldWalk::kStartSeconds - 0.03F);
    let_go(1.0F);
    EXPECT_EQ(metres(), 0.0F);
    hold(HeldWalk::kEitherStartSeconds - 0.03F, PinchUse::Either);
    let_go(1.0F);
    EXPECT_EQ(metres(), 0.0F);
}

TEST_F(HeldWalkTest, AShortPinchIsHardlyAStep) {
    hold(HeldWalk::kTapSeconds / 2);
    let_go(1.0F);
    EXPECT_LT(metres(), 0.15F);
}

TEST_F(HeldWalkTest, APinchThatMeansSomethingElseDoesNotWalk) {
    goal_.reset();
    hold(2.0F, PinchUse::Either);
    EXPECT_EQ(metres(), 0.0F);
    EXPECT_FALSE(held_walk_.is_on());
}

TEST_F(HeldWalkTest, TappingFromPlaceToPlaceDoesNotStop) {
    hold(2.0F);
    let_go(0.2F);
    goal_ = WalkGoal{.place = {{-30.0F, -300.0F}}};
    hold(1.0F);
    EXPECT_GT(slowest_, 0.8F * Pace{}.walk);
    EXPECT_LE(fastest_, Pace{}.walk + 0.001F) << "that is no run";
    ASSERT_TRUE(held_walk_.destination());
    EXPECT_EQ(held_walk_.destination()->x, -30.0F);
    let_go(0.4F);
    hold(1.0F);
    EXPECT_GT(slowest_, 0.4F * Pace{}.walk);
}

TEST_F(HeldWalkTest, AShortPinchBeforeAHeldOneRuns) {
    held_walk_.set_may_run(true);
    hold(0.12F);
    let_go(0.2F);
    hold(3.0F);
    EXPECT_NEAR(speed(), 2.0F * Pace{}.walk, 0.01F);
}

TEST_F(HeldWalkTest, NobodyRunsWithoutTheSettingOrAfterAPause) {
    hold(0.12F);
    let_go(0.2F);
    hold(3.0F);
    EXPECT_LE(fastest_, Pace{}.walk + 0.001F);
    let_go(2.0F);
    held_walk_.set_may_run(true);
    hold(0.12F);
    let_go(HeldWalk::kAgainSeconds + 0.1F);
    hold(3.0F);
    EXPECT_LE(fastest_, Pace{}.walk + 0.001F);
}

TEST_F(HeldWalkTest, GivesWayToOtherControls) {
    hold(2.0F);
    held_walk_.give_way();
    go_on(1.0F);
    EXPECT_EQ(speed(), 0.0F) << "the same pinch does not start again";
}

}  // namespace
}  // namespace vw::client
