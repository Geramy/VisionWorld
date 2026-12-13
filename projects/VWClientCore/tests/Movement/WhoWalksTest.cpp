#include <VWClientCore/Movement/HeldWalk.hpp>
#include <VWClientCore/Movement/PinchControls.hpp>
#include <VWClientCore/Movement/PinchTracker.hpp>
#include <VWClientCore/Movement/WalkingHand.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <vector>

namespace vw::client {
namespace {

constexpr float kFrameSeconds = 1.0F / 90.0F;

/// All the way from what the system reports to how the player moves, with both ways to walk.
class WhoWalksTest : public testing::Test {
protected:
    void report(Hand hand, bool is_held, float x = 0.0F, float y = 0.0F, float z = 0.0F) {
        held_ = tracker_.update({.id = static_cast<int>(hand) + 1,
                                 .hand = hand,
                                 .is_held = is_held,
                                 .seconds = seconds_,
                                 .x = x,
                                 .y = y,
                                 .z = z,
                                 .ray = Ray{{0, 1.5F, 0}, {0, -0.1F, -1}}});
    }

    /// How far each way of walking would take them in one frame, as shares of full speed.
    float frame() {
        seconds_ += static_cast<double>(kFrameSeconds);
        const auto hand = walking_.choose(held_.moving());
        const auto aim = [](const Pinch&) { return WalkGoal{.place = WalkGoal::Place{0, -50}}; };
        last_ = walk_.update(hand, {}, {}, kFrameSeconds, aim);
        const auto push = push_.read(hand, {}, kFrameSeconds);
        return size_of(last_) + size_of(push);
    }

    /// Moves the hand by half a metre to all sides for a second each.
    float wave(Hand hand) {
        float moved = 0.0F;
        for (const auto& [x, y, z] : std::vector<std::array<float, 3>>{
                 {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}, {1, 1, -1}}) {
            for (int i = 0; i < 90; ++i) {
                const auto way = 0.5F * std::sin(static_cast<float>(i) / 90.0F * 3.14F);
                report(hand, true, x * way, y * way, z * way);
                moved += frame();
            }
        }
        report(hand, false);
        for (int i = 0; i < 90; ++i) {
            moved += frame();
        }
        return moved;
    }

    static float size_of(const WalkInput& input) {
        return std::abs(input.right) + std::abs(input.forward) + std::abs(input.run) +
               std::abs(static_cast<float>(input.turns_right)) + (input.jump.jumps ? 1.0F : 0.0F);
    }

    PinchTracker tracker_{WalkingWith::Left};
    HeldPinches held_;
    WalkingHand walking_;
    HeldWalk walk_;
    PinchControls push_;
    WalkInput last_;
    double seconds_ = 0.0;
};

TEST_F(WhoWalksTest, TheRightHandNeverMovesThePlayerWhateverItDoes) {
    walk_.set_may_run(true);
    EXPECT_FLOAT_EQ(wave(Hand::Right), 0.0F);
    EXPECT_FLOAT_EQ(wave(Hand::Right), 0.0F);
    EXPECT_GT(wave(Hand::Left), 100.0F) << "the left one does";
}

TEST_F(WhoWalksTest, AnUnknownHandDoesNotEitherWhereHandsHaveNames) {
    report(Hand::Right, true);
    report(Hand::Right, false);
    walk_.set_may_run(true);
    EXPECT_FLOAT_EQ(wave(Hand::Unknown), 0.0F);
    EXPECT_FLOAT_EQ(wave(Hand::Unknown), 0.0F);
}

TEST_F(WhoWalksTest, AnUnknownHandWalksWhereNoHandHasAName) {
    EXPECT_GT(wave(Hand::Unknown), 100.0F);
}

TEST_F(WhoWalksTest, TheOtherHandChangesNothingInTheWalk) {
    for (const auto other : {Hand::Right, Hand::Unknown}) {
        std::vector<float> alone;
        std::vector<float> together;
        for (auto* walk : {&alone, &together}) {
            walk_ = {};
            for (int i = 0; i < 180; ++i) {
                report(Hand::Left, true);
                if (walk == &together && i >= 60 && i < 120) {
                    report(other, true, 0.01F * static_cast<float>(i), 0.3F, -0.5F);
                } else if (walk == &together && i == 120) {
                    report(other, false);
                }
                static_cast<void>(frame());
                walk->push_back(last_.forward);
            }
            report(Hand::Left, false);
            static_cast<void>(frame());
        }
        EXPECT_EQ(alone, together);
        EXPECT_GT(alone.back(), 0.9F);
    }
}

TEST_F(WhoWalksTest, TheRightHandDoesNotTakeOverWhenTheLeftLetsGo) {
    for (int i = 0; i < 90; ++i) {
        report(Hand::Left, true);
        report(Hand::Right, true);
        static_cast<void>(frame());
    }
    EXPECT_GT(last_.forward, 0.9F);
    report(Hand::Left, false);
    for (int i = 0; i < 90; ++i) {
        report(Hand::Right, true, 0.3F, 0, -0.5F);
        static_cast<void>(frame());
    }
    EXPECT_FLOAT_EQ(size_of(last_), 0.0F);
}

}  // namespace
}  // namespace vw::client
