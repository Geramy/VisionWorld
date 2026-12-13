#include <VWClientCore/World/ForwardWalk.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr float kFrameSeconds = 1.0F / 90.0F;

TEST(ForwardWalkTest, StandsWhenTheyWereGuessedTooFarAheadAndIsRightInTheEnd) {
    ForwardWalk walk;
    auto shown = 0.0F;
    for (int frame = 1; frame <= 90; ++frame) {
        shown = walk.next({static_cast<float>(frame) * 0.015F, 0, 0}, {1.35F, 0, 0}, kFrameSeconds).x;
    }
    EXPECT_FLOAT_EQ(shown, 1.35F);
    for (int frame = 0; frame < 1000; ++frame) {
        const auto next = walk.next({1.25F, 0, 0}, {}, kFrameSeconds).x;
        EXPECT_GT(next, shown - 0.0005F);
        shown = next;
    }
    EXPECT_NEAR(shown, 1.25F, 0.001F);
    EXPECT_EQ(walk.take_steps_back(), 0U);
}

TEST(ForwardWalkTest, LetsThemTurnRoundAndCountsWhoIsPutBack) {
    ForwardWalk walk;
    static_cast<void>(walk.next({}, {1, 0, 0}, kFrameSeconds));
    static_cast<void>(walk.next({0.011F, 0, 0}, {1, 0, 0}, kFrameSeconds));
    EXPECT_NEAR(walk.next({0.0F, 0, 0}, {-1, 0, 0}, kFrameSeconds).x, 0.0F, 0.0001F);
    EXPECT_EQ(walk.take_steps_back(), 0U);
    EXPECT_FLOAT_EQ(walk.next({5, 0, 0}, {1, 0, 0}, kFrameSeconds).x, 5.0F);
    EXPECT_FLOAT_EQ(walk.next({1, 0, 0}, {1, 0, 0}, kFrameSeconds).x, 1.0F);
    EXPECT_EQ(walk.take_steps_back(), 1U);
    EXPECT_EQ(walk.take_steps_back(), 0U);
}

}  // namespace
}  // namespace vw::client
