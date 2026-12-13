#include <VWClientCore/Hud/HudWake.hpp>

#include <VWClientCore/Hud/HudSpots.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::client {
namespace {

class HudWakeTest : public testing::Test {
protected:
    void look(float pitch, float seconds) {
        constexpr float kFrame = 1.0F / 90.0F;
        for (auto passed = 0.0F; passed < seconds; passed += kFrame) {
            wake_.update(pitch * HudSpots::kDegree, kFrame);
        }
    }

    HudWake wake_;
};

TEST_F(HudWakeTest, RestsWhileThePlayerLooksAhead) {
    look(0, 1);
    EXPECT_EQ(wake_.amount(), 0);
    look(-5, 1);
    EXPECT_EQ(wake_.amount(), 0) << "a small nod";
}

TEST_F(HudWakeTest, WakesWithinAFifthOfASecond) {
    look(0, 1);
    look(-9, 0.1F);
    EXPECT_GT(wake_.amount(), 0);
    EXPECT_LT(wake_.amount(), 1) << "softly";
    look(-9, 0.12F);
    EXPECT_EQ(wake_.amount(), 1);
}

TEST_F(HudWakeTest, DoesNotFlickerBetweenTheTwo) {
    look(0, 1);
    look(-8, 0.5F);
    for (int i = 0; i < 20; ++i) {
        look(-6, 0.2F);
        EXPECT_EQ(wake_.amount(), 1);
        look(-2, 0.2F);
        EXPECT_EQ(wake_.amount(), 1) << "only for a moment";
    }
}

TEST_F(HudWakeTest, RestsAgainAfterAMoment) {
    look(0, 1);
    look(-15, 5);
    look(0, 0.6F);
    EXPECT_EQ(wake_.amount(), 1);
    look(0, 1);
    EXPECT_EQ(wake_.amount(), 0);
}

TEST_F(HudWakeTest, LearnsHowSomeoneHoldsTheirHead) {
    look(-6, 120);
    look(-9, 1);
    EXPECT_EQ(wake_.amount(), 0);
    look(-15, 0.5F);
    EXPECT_EQ(wake_.amount(), 1);
    look(-6, 2);
    EXPECT_EQ(wake_.amount(), 0);
}

TEST_F(HudWakeTest, RestsAgainAlsoWhenTheHeadSinks) {
    look(0, 1);
    look(-15, 3);
    look(-6, 8);
    EXPECT_EQ(wake_.amount(), 0);
}

TEST_F(HudWakeTest, NewsWakeItWhileTheyLast) {
    look(0, 1);
    wake_.update(0, 0.3F, true);
    EXPECT_EQ(wake_.amount(), 1);
    look(0, 1);
    EXPECT_EQ(wake_.amount(), 0);
}

TEST_F(HudWakeTest, ComingBackFromTheSkyWakesNothing) {
    look(40, 30);
    look(-2, 0.5F);
    EXPECT_EQ(wake_.amount(), 0);
}

TEST_F(HudWakeTest, StaysWhileOneLooksAtIt) {
    look(0, 1);
    look(-12, 60);
    EXPECT_EQ(wake_.amount(), 1);
}

TEST_F(HudWakeTest, WhoLooksDownAtTheBeginningSeesIt) {
    look(-25, 0.5F);
    EXPECT_EQ(wake_.amount(), 1);
}

}  // namespace
}  // namespace vw::client
