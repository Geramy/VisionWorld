#include <VWClientCore/Touch/ScreenSteering.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(ScreenSteeringTest, RunsByDefaultAndTogglesOnEachClick) {
    ScreenSteering controls;
    EXPECT_FLOAT_EQ(controls.read({.left_y = 1}, {}, {}, false).run, 1);
    const auto partway = controls.read({.left_y = 0.5F}, {}, {}, false);
    EXPECT_GT(partway.forward, 0);
    EXPECT_LT(partway.forward, 1);
    EXPECT_FLOAT_EQ(partway.run, partway.forward);

    const Sticks pressed{.left_y = 1, .is_pressed = true};
    EXPECT_FLOAT_EQ(controls.read(pressed, {}, {}, false).run, 0);
    EXPECT_FLOAT_EQ(controls.read(pressed, {}, {}, false).run, 0);
    EXPECT_FLOAT_EQ(controls.read({.left_y = 1}, {}, {}, false).run, 0);
    EXPECT_FLOAT_EQ(controls.read(pressed, {}, {}, false).run, 1);
}

TEST(ScreenSteeringTest, TheLastMovingInputOwnsTheStop) {
    ScreenSteering controls;
    EXPECT_FALSE(controls.read({}, {}, {}, false).uses_screen_controller);
    EXPECT_TRUE(controls.read({.left_y = 1}, {}, {}, false).uses_screen_controller);
    EXPECT_TRUE(controls.read({}, {}, {}, false).uses_screen_controller);
    const auto keys = controls.read({.left_y = 0.5F}, {}, {.right = 1}, false);
    EXPECT_FLOAT_EQ(keys.right, 1);
    EXPECT_FALSE(keys.uses_screen_controller);
    EXPECT_FALSE(controls.read({}, {}, {}, false).uses_screen_controller);
    EXPECT_TRUE(controls.read({.left_y = 1}, {}, {}, false).uses_screen_controller);
    const auto touch = controls.read({}, {.forward = 0.5F}, {}, false);
    EXPECT_FLOAT_EQ(touch.forward, 0.5F);
    EXPECT_FALSE(touch.uses_screen_controller);
}

TEST(ScreenSteeringTest, AClickHeldThroughTheMenuDoesNotChangeRunning) {
    ScreenSteering controls;
    EXPECT_FLOAT_EQ(controls.read({.left_y = 1}, {}, {}, false).run, 1);
    const Sticks pressed{.left_y = 1, .is_pressed = true};
    const auto paused = controls.read(pressed, {}, {}, true);
    EXPECT_FLOAT_EQ(paused.forward, 0);
    EXPECT_TRUE(paused.uses_screen_controller);
    EXPECT_FLOAT_EQ(controls.read(pressed, {}, {}, false).run, 1);
    EXPECT_FLOAT_EQ(controls.read({.left_y = 1}, {}, {}, false).run, 1);
    EXPECT_FLOAT_EQ(controls.read(pressed, {}, {}, false).run, 0);
}

TEST(ScreenSteeringTest, HoldingAWhileClosingAMenuDoesNotJump) {
    ScreenSteering controls;
    EXPECT_FALSE(controls.read({}, {}, {}, true).jump.jumps);
    // The button closed the menu before the drawing thread sampled it.
    EXPECT_FALSE(controls.read({.is_jumping = true}, {}, {}, false).jump.jumps);
    EXPECT_FALSE(controls.read({.is_jumping = true}, {}, {}, false).jump.jumps);
    EXPECT_FALSE(controls.read({}, {}, {}, false).jump.jumps);
    const auto press = controls.read({.is_jumping = true}, {}, {}, false).jump;
    EXPECT_TRUE(press.jumps);
    EXPECT_TRUE(press.controller_press);
}

}  // namespace
}  // namespace vw::client
