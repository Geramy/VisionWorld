#include <VWClientCore/Jump/SwingDetector.hpp>

#include "BodyMoves.hpp"

#include <gtest/gtest.h>

#include <algorithm>

namespace vw::client {
namespace {

/// Below the neck, beside the body.
constexpr float kDown = -0.60F;

struct Hands {
    BodyMoves left{kDown};
    BodyMoves right{kDown};
    bool is_busy = false;
    /// A real hand tracker misses a frame now and then.
    bool is_hidden = false;
};

int swings(const Hands& hands) {
    SwingDetector detector;
    const auto left = hands.left.measured(1);
    const auto right = hands.right.measured(2);
    int count = 0;
    auto seconds = 100.0;
    for (std::size_t i = 0; i < std::min(left.size(), right.size()); ++i) {
        seconds += BodyMoves::kFrameSeconds;
        const auto seen = hands.is_hidden ? std::nullopt : std::optional{left[i]};
        count += detector.watch(seconds, seen, right[i], hands.is_busy) ? 1 : 0;
    }
    return count;
}

TEST(SwingDetectorTest, BothHandsTogetherJumpOnceForEachSwing) {
    Hands hands;
    for (auto* hand : {&hands.left, &hands.right}) {
        hand->hold(1).move_to(0.0F, 0.3F).hold(0.2F).move_to(kDown, 0.4F).hold(0.5F).move_to(-0.1F, 0.3F).hold(1);
    }
    EXPECT_EQ(swings(hands), 2);

    hands.is_busy = true;
    EXPECT_EQ(swings(hands), 0) << "while a hand pinches";
    hands.is_busy = false;
    hands.is_hidden = true;
    EXPECT_EQ(swings(hands), 0) << "with one hand out of sight";
}

TEST(SwingDetectorTest, OneHandIsNotEnough) {
    Hands hands;
    hands.left.hold(1).move_to(0.1F, 0.3F).hold(2);
    hands.right.hold(4);
    EXPECT_EQ(swings(hands), 0) << "raises one hand";

    Hands waving;
    waving.left.hold(1).move_to(0.1F, 0.4F).sway(0.10F, 3.0F, 4);
    waving.right.hold(8);
    EXPECT_EQ(swings(waving), 0) << "waves";

    Hands walking;
    walking.left.hold(1).sway(0.15F, 1.0F, 6);
    walking.right.hold(1.5F).sway(0.15F, 1.0F, 6);
    EXPECT_EQ(swings(walking), 0) << "swings the arms in turn";
}

TEST(SwingDetectorTest, SlowHandsDoNotJump) {
    for (const auto seconds : {0.6F, 1.0F, 2.0F}) {
        Hands hands;
        hands.left.hold(1).move_to(0.0F, seconds).hold(1);
        hands.right.hold(1).move_to(0.0F, seconds).hold(1);
        EXPECT_EQ(swings(hands), 0) << "in " << seconds;
    }
    Hands waving;
    for (auto* hand : {&waving.left, &waving.right}) {
        hand->hold(1).move_to(0.1F, 0.7F).sway(0.08F, 2.0F, 4);
    }
    EXPECT_EQ(swings(waving), 0) << "waves with both";
}

/// The hands are free again after a pinch, but still in the middle of a move.
TEST(SwingDetectorTest, LettingGoIsNoSwing) {
    SwingDetector detector;
    BodyMoves moves{kDown};
    moves.hold(1).move_to(0.0F, 0.3F).hold(0.5F);
    const auto& heights = moves.heights();
    auto seconds = 100.0;
    for (std::size_t i = 0; i < heights.size(); ++i) {
        seconds += BodyMoves::kFrameSeconds;
        EXPECT_FALSE(detector.watch(seconds, heights[i], heights[i], i < 102));
    }
}

}  // namespace
}  // namespace vw::client
