#include <VWClientCore/Movement/StickControls.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(StickControlsTest, TheLeftStickWalks) {
    StickControls controls;
    EXPECT_FLOAT_EQ(controls.read({.left_x = 0.1F}).right, 0.0F);
    EXPECT_FLOAT_EQ(controls.read({.left_y = 1.0F}).forward, 1.0F);
    EXPECT_FLOAT_EQ(controls.read({.left_x = -1.0F}).right, -1.0F);
    EXPECT_FLOAT_EQ(controls.read({.left_y = 1.0F}).run, 0.0F);
    EXPECT_FLOAT_EQ(controls.read({.left_y = 1.0F, .is_pressed = true}).run, 1.0F);
}

TEST(StickControlsTest, EachPushOfTheRightStickTurnsOnce) {
    StickControls controls;
    EXPECT_EQ(controls.read({.right_x = 0.9F}).turns_right, 1);
    EXPECT_EQ(controls.read({.right_x = 1.0F}).turns_right, 0);
    EXPECT_EQ(controls.read({.right_x = 0.5F}).turns_right, 0);
    EXPECT_EQ(controls.read({.right_x = 0.9F}).turns_right, 0);
    EXPECT_EQ(controls.read({.right_x = 0.0F}).turns_right, 0);
    EXPECT_EQ(controls.read({.right_x = -0.9F}).turns_right, -1);
}

}  // namespace
}  // namespace vw::client
