#include <VWClientCore/Movement/PinchControls.hpp>
#include <VWClientCore/Movement/Walker.hpp>

#include "FlatGround.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <numeric>
#include <random>
#include <vector>

namespace vw::client {
namespace {

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;
constexpr float kFrameSeconds = 1.0F / 90.0F;
constexpr float kNeck = 1.4F;

/// How unevenly they move from one frame to the next, as a share of the mean.
struct Unevenness {
    float spread;
    float largest_change;
};

Unevenness walk_with_shaky_hand(float push_metres, float head_degrees, unsigned seed) {
    constexpr float kShakeMetres = 0.002F;
    constexpr int kFramesPerReport = 3;
    constexpr int kSettledAfter = 360;
    constexpr int kFrames = 1800;
    const FlatGround flat;
    Walker<FlatGround> walker{flat};
    walker.set_pace(Pace::of(WalkingSpeed::Normal, true));
    PinchControls controls;
    controls.set_reach({}, true);
    std::mt19937 random{seed};
    std::normal_distribution<float> shake{0.0F, kShakeMetres};
    Pinch hand{1, 0.2F, 1, -0.4F};
    std::vector<float> steps;
    for (int frame = 0; frame < kFrames; ++frame) {
        const auto seconds = static_cast<float>(frame) * kFrameSeconds;
        if (frame % kFramesPerReport == 0) {
            const auto pushed = push_metres * std::min(seconds, 1.0F);
            hand = {1, 0.2F + shake(random), 1, -0.4F - pushed + shake(random)};
        }
        const PlayerStance head{0, 0, head_degrees * kDegree * std::sin(std::max(seconds - 2, 0.0F))};
        const auto before = walker.room();
        walker.step(controls.read(hand, {head, kNeck}, kFrameSeconds), head, kFrameSeconds);
        if (frame > kSettledAfter) {
            steps.push_back(std::hypot(walker.room().x() - before.x(), walker.room().z() - before.z()));
        }
    }
    const auto count = static_cast<float>(steps.size());
    const auto mean = std::accumulate(steps.begin(), steps.end(), 0.0F) / count;
    auto squares = 0.0F;
    auto change = 0.0F;
    for (std::size_t i = 1; i < steps.size(); ++i) {
        squares += (steps[i] - mean) * (steps[i] - mean);
        change = std::max(change, std::abs(steps[i] - steps[i - 1]));
    }
    return {std::sqrt(squares / count) / mean, change / mean};
}

TEST(EvenWalkTest, AShakyHandWithThirtyReportsASecondWalksEvenly) {
    for (const auto push : {0.027F, 0.055F, 0.09F}) {
        for (const auto head_degrees : {0.0F, 30.0F, 90.0F}) {
            for (unsigned seed = 1; seed <= 30; ++seed) {
                const auto walk = walk_with_shaky_hand(push, head_degrees, seed);
                EXPECT_LT(walk.spread, 0.04F) << push << " m, head turning by " << head_degrees;
                EXPECT_LT(walk.largest_change, 0.01F)
                    << push << " m, head turning by " << head_degrees;
            }
        }
    }
}

/// The whole body turns, quickly or slowly, with a hand that trembles.
TEST(EvenWalkTest, AShakyHandThatTurnsWithTheBodyDoesNotPush) {
    for (const auto degrees_per_second : {10.0F, 30.0F, 120.0F}) {
        PinchControls controls;
        std::mt19937 random{1};
        std::normal_distribution<float> shake{0.0F, 0.001F};
        Pinch hand{1, 0.0F, 1, -0.45F};
        static_cast<void>(controls.read(hand, {{}, kNeck}, kFrameSeconds));
        const auto frames = static_cast<int>(90.0F / degrees_per_second / kFrameSeconds);
        for (int frame = 0; frame < frames; ++frame) {
            const auto yaw =
                degrees_per_second * kDegree * static_cast<float>(frame) * kFrameSeconds;
            if (frame % 3 == 0) {
                hand = {1, -0.45F * std::sin(yaw) + shake(random), 1,
                        -0.45F * std::cos(yaw) + shake(random)};
            }
            const auto input = controls.read(hand, {{0, 0, yaw}, kNeck}, kFrameSeconds);
            EXPECT_LT(std::hypot(input.right, input.forward), 0.1F) << degrees_per_second;
        }
    }
}

}  // namespace
}  // namespace vw::client
