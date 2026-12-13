#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Movement/HeldWalk.hpp>
#include <VWClientCore/Movement/PinchClaims.hpp>
#include <VWClientCore/Movement/WalkAim.hpp>
#include <VWClientCore/Movement/Walker.hpp>
#include <VWClientCore/Movement/WalkingHand.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <optional>
#include <vector>

namespace vw::client {
namespace {

constexpr float kFrameSeconds = 1.0F / 90.0F;

class Meadow : public IGround<Meadow> {
    friend IGround<Meadow>;

    [[nodiscard]] GroundPoint do_at(float, float) const { return {1.0F, 0, 0}; }
    [[nodiscard]] float do_sea_level() const { return 0.0F; }
};

/// Somebody in the middle of a meadow who holds a pinch of their left hand, from what the
/// hands do up to the place where they then stand.
class WalkAimTest : public testing::Test {
protected:
    /// How far they go who look this many degrees above the horizon.
    float walked(float degrees_up, float seconds, Hand hand = Hand::Left, float eyes = 1.6F) {
        Walker<Meadow> walker{meadow_};
        HeldWalk held_walk;
        WalkingHand walking_hand;
        PinchClaims claims;
        const auto up = body::degrees(degrees_up);
        const Pinch pinch{.number = 1,
                          .ray = Ray{{0, eyes, 0}, {0, std::sin(up), -std::cos(up)}},
                          .use = hand == Hand::Left ? PinchUse::Moves : PinchUse::Clicks,
                          .hand = hand};
        walker.step({}, {}, kFrameSeconds);
        for (float now = 0.0F; now < seconds + 1.0F; now += kFrameSeconds) {
            HeldPinches held_now{.walking = std::nullopt, .other = other_};
            if (now < seconds) {
                held_now.walking = pinch;
            }
            claims.update(held_now);
            const auto here = walker.room().to_world({});
            auto room = walker.room();
            room.set_height(walker.view_height());
            const WalkAim<Meadow> aim{room, here, people_, meadow_, {}};
            const auto held = walking_hand.choose(claims.unclaimed().moving());
            walker.step(held_walk.update(held, here, people_, kFrameSeconds, aim), {}, kFrameSeconds);
        }
        const auto there = walker.room().to_world({});
        return std::hypot(there.x, there.z);
    }

    Meadow meadow_;
    std::vector<AvatarPose> people_;
    /// What the other hand holds all the while.
    std::optional<Pinch> other_;
};

constexpr float kLongSeconds = 1.2F;

TEST_F(WalkAimTest, AHeldLeftPinchWalksWhereverTheyLook) {
    for (const auto degrees_up : {60.0F, 20.0F, 1.0F, -1.0F, -10.0F, -30.0F, -50.0F, -80.0F}) {
        EXPECT_GT(walked(degrees_up, 3.0F), 4.5F) << degrees_up;
        EXPECT_GT(walked(degrees_up, 0.5F), 0.4F) << "also a short one, " << degrees_up;
    }
}

TEST_F(WalkAimTest, WalksToPeopleAlsoPastOnesSomebodyStandsIn) {
    people_ = {{.player = PlayerId{2}, .offset = {0, 1.0F, -6.0F}},
               {.player = PlayerId{3}, .offset = {0.1F, 1.0F, 0}}};
    EXPECT_GT(walked(-5.0F, kLongSeconds), 1.0F);
}

TEST_F(WalkAimTest, SomebodyWhoSitsWalksToTheGroundBeforeThem) {
    for (const auto degrees_up : {-10.0F, -20.0F, -30.0F, -40.0F, -50.0F}) {
        EXPECT_GT(walked(degrees_up, 3.0F, Hand::Left, 1.1F), 4.5F) << degrees_up;
    }
}

TEST_F(WalkAimTest, APersonAtArmsLengthDoesNotHoldThemBack) {
    for (const auto metres : {0.5F, 1.0F, 1.5F, 2.0F}) {
        people_ = {{.player = PlayerId{2}, .offset = {0, 1.0F, -metres}}};
        EXPECT_GT(walked(-5.0F, kLongSeconds), 1.0F) << metres;
    }
}

TEST_F(WalkAimTest, TheLeftHandWalksWhileTheRightOneHoldsAPinch) {
    other_ = Pinch{.number = 7, .use = PinchUse::Clicks, .hand = Hand::Right};
    EXPECT_GT(walked(-10.0F, kLongSeconds), 1.0F);
}

TEST_F(WalkAimTest, TheRightHandStandsStill) {
    EXPECT_EQ(walked(-10.0F, kLongSeconds, Hand::Right), 0.0F);
}

}  // namespace
}  // namespace vw::client
