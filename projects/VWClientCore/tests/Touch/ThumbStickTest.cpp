#include <VWClientCore/Touch/ThumbStick.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::client {
namespace {

WalkInput pushed(float right, float down) {
    ThumbStick stick;
    stick.begin({100, 300}, {100, 300});
    stick.move({100 + right, 300 + down});
    return stick.read();
}

TEST(ThumbStickTest, RestsWithoutAThumb) {
    const ThumbStick stick;
    EXPECT_EQ(stick.read().forward, 0.0F);
    EXPECT_FALSE(stick.middle());
}

TEST(ThumbStickTest, AThumbThatRestsDoesNotWalk) {
    EXPECT_EQ(pushed(4, -4).forward, 0.0F);
    EXPECT_EQ(pushed(4, -4).right, 0.0F);
}

TEST(ThumbStickTest, UpIsForward) {
    EXPECT_FLOAT_EQ(pushed(0, -ThumbStick::kRadiusPoints).forward, 1.0F);
    EXPECT_FLOAT_EQ(pushed(0, ThumbStick::kRadiusPoints).forward, -1.0F);
    EXPECT_FLOAT_EQ(pushed(ThumbStick::kRadiusPoints, 0).right, 1.0F);
}

TEST(ThumbStickTest, IsNeverPushedFurtherThanFully) {
    const auto input = pushed(200, -200);
    EXPECT_NEAR(std::hypot(input.right, input.forward), 1.0F, 1e-5F);
}

TEST(ThumbStickTest, RunsBeyondItsRim) {
    EXPECT_EQ(pushed(0, -ThumbStick::kRadiusPoints).run, 0.0F);
    EXPECT_FLOAT_EQ(pushed(0, -ThumbStick::kRunPoints).run, 1.0F);
    const auto half = (ThumbStick::kRadiusPoints + ThumbStick::kRunPoints) / 2.0F;
    EXPECT_FLOAT_EQ(pushed(0, -half).run, 0.5F);
}

TEST(ThumbStickTest, AThumbBesideTheMiddlePushesAtOnce) {
    ThumbStick stick;
    stick.begin({100, 300}, {100, 260});
    EXPECT_GT(stick.read().forward, 0.5F);
    EXPECT_FLOAT_EQ(stick.middle()->y, 300.0F);
    EXPECT_FLOAT_EQ(stick.knob().y, 260.0F);
}

TEST(ThumbStickTest, TheKnobStaysOnTheStick) {
    ThumbStick stick;
    stick.begin({100, 300}, {100, 300});
    stick.move({100, 100});
    EXPECT_FLOAT_EQ(stick.knob().y, 300 - ThumbStick::kRadiusPoints);
    stick.end();
    EXPECT_EQ(stick.read().forward, 0.0F);
}

}  // namespace
}  // namespace vw::client
