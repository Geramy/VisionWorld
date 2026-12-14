#include <VWClientCore/Movement/StickControls.hpp>
#include <VWClientCore/Movement/Walker.hpp>

#include "FlatGround.hpp"

#include <gtest/gtest.h>

#include <numbers>

namespace vw::client {
namespace {

TEST(StickControlsTest, TheLeftStickWalks) {
    EXPECT_FLOAT_EQ(StickControls::read({.left_x = 0.1F}).right, 0.0F);
    EXPECT_FLOAT_EQ(StickControls::read({.left_y = 1.0F}).forward, 1.0F);
    EXPECT_FLOAT_EQ(StickControls::read({.left_x = -1.0F}).right, -1.0F);
    EXPECT_FLOAT_EQ(StickControls::read({.left_y = 1.0F}).run, 0.0F);
    EXPECT_FLOAT_EQ(StickControls::read({.left_y = 1.0F, .is_pressed = true}).run, 1.0F);
}

TEST(StickControlsTest, TheRightStickTurnsFasterWhenPushedFurther) {
    const auto rate = [](float push) { return StickControls::read({.right_x = push}).yaw_speed_right; };
    constexpr auto kFull = std::numbers::pi_v<float> / 2.0F;
    EXPECT_FLOAT_EQ(rate(0.15F), 0.0F);
    EXPECT_FLOAT_EQ(rate(-0.15F), 0.0F);
    EXPECT_FLOAT_EQ(StickControls::read({.right_y = 1.0F}).yaw_speed_right, 0.0F);
    EXPECT_FLOAT_EQ(rate(1.0F), kFull);
    EXPECT_FLOAT_EQ(rate(-1.0F), -kFull);
    EXPECT_FLOAT_EQ(rate(0.575F), kFull / 2.0F);
    EXPECT_FLOAT_EQ(rate(-0.575F), -kFull / 2.0F);
}

TEST(StickControlsTest, HoldingTheRightStickKeepsTurningAboutThePlayer) {
    const FlatGround flat;
    constexpr PlayerStance kPlayer{0.5F, -0.7F, 0.2F};
    constexpr auto kHalfSecond = std::numbers::pi_v<float> / 4.0F;
    for (const int fps : {30, 60, 90}) {
        Walker walker{flat};
        const auto before = walker.room().to_world(kPlayer);
        const auto seconds = 1.0F / static_cast<float>(fps);
        for (int frame = 0; frame < fps; ++frame) {
            walker.step(StickControls::read({.right_x = 1.0F}), kPlayer, seconds);
            if (frame + 1 == fps / 2) {
                EXPECT_NEAR(walker.room().yaw(), -kHalfSecond, 1e-4F) << fps;
            }
        }
        const auto after = walker.room().to_world(kPlayer);
        EXPECT_NEAR(after.x, before.x, 1e-4F) << fps;
        EXPECT_NEAR(after.z, before.z, 1e-4F) << fps;
        EXPECT_NEAR(after.yaw, before.yaw - 2.0F * kHalfSecond, 1e-4F) << fps;

        walker.step(StickControls::read({}), kPlayer, seconds);
        EXPECT_FLOAT_EQ(walker.room().to_world(kPlayer).yaw, after.yaw);
        walker.step(StickControls::read({.right_x = -1.0F}), kPlayer, seconds);
        EXPECT_GT(walker.room().to_world(kPlayer).yaw, after.yaw);
    }
}

}  // namespace
}  // namespace vw::client
