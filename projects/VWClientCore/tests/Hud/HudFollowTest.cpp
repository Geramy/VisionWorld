#include <VWClientCore/Hud/HudFollow.hpp>

#include <VWClientCore/Hud/HudLayout.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace vw::client {
namespace {

constexpr auto kDegree = HudSpots::kDegree;

class HudFollowTest : public testing::Test {
protected:
    HudFollowTest() { look(0, 0, 0.1F); }

    void look(float yaw, float pitch, float seconds) {
        constexpr float kFrame = 1.0F / 90.0F;
        for (auto passed = 0.0F; passed < seconds; passed += kFrame) {
            const auto before = follow_.way().yaw;
            follow_.update({.yaw = yaw * kDegree, .pitch = pitch * kDegree}, kFrame);
            fastest_ = std::max(fastest_, std::abs(follow_.way().yaw - before) / kFrame);
        }
        yaw_ = yaw;
        pitch_ = pitch;
    }

    /// From the middle of the view, in degrees, to the left.
    [[nodiscard]] float aside() const {
        return std::remainder(follow_.way().yaw - yaw_ * kDegree, 2 * std::numbers::pi_v<float>) / kDegree;
    }
    /// How high the row is in the view, in degrees.
    [[nodiscard]] float height() const { return follow_.way().pitch / kDegree - pitch_ + kRow; }

    static constexpr float kRow = -20;
    HudFollow follow_;
    float fastest_ = 0.0F;
    float yaw_ = 0.0F;
    float pitch_ = 0.0F;
};

TEST_F(HudFollowTest, SmallTurnsMoveNothing) {
    look(6, 0, 2);
    EXPECT_FLOAT_EQ(aside(), -6);
    look(-6, 3, 2);
    EXPECT_FLOAT_EQ(aside(), 6);
    EXPECT_EQ(fastest_, 0.0F);
}

TEST_F(HudFollowTest, LookingDownAtTheRowBringsItToTheMiddle) {
    auto last = height();
    for (auto pitch = 0.0F; pitch >= kRow; pitch -= 1.0F) {
        look(0, pitch, 0.5F);
        EXPECT_GE(height(), last) << pitch;
        last = height();
    }
    EXPECT_NEAR(height(), 0, 0.1F);
}

TEST_F(HudFollowTest, TheOutermostButtonDoesNotRunAway) {
    look(0, -20, 1);
    for (const auto yaw : {14.0F, -14.0F}) {
        look(yaw, -20, 3);
        EXPECT_NEAR(aside(), -yaw, 0.01F) << "still where it was in the room";
    }
}

TEST_F(HudFollowTest, ComesAlongSoftlyAfterALargeTurn) {
    look(60, 0, 0.05F);
    EXPECT_LE(std::abs(aside()), 32.1F) << "stays in the view";
    look(60, 0, 2);
    EXPECT_NEAR(aside(), 0, 0.5F);
    EXPECT_EQ(std::exchange(fastest_, 0.0F) > 0.0F, true);
    look(60, 0, 1);
    EXPECT_EQ(fastest_, 0.0F) << "and is still again";
}

TEST_F(HudFollowTest, NeverSwingsPast) {
    look(25, 0, 0.1F);
    auto last = aside();
    for (int i = 0; i < 200; ++i) {
        look(25, 0, 0.01F);
        EXPECT_GE(aside(), last - 1e-4F);
        EXPECT_LE(aside(), 0.01F);
        last = aside();
    }
}

TEST_F(HudFollowTest, AGlanceUpMovesNothing) {
    look(0, 40, 1);
    look(0, 0, 0.1F);
    EXPECT_FLOAT_EQ(height(), kRow);
}

TEST_F(HudFollowTest, WhoLiesBackHasItBelowTheirView) {
    look(0, 55, 4);
    EXPECT_NEAR(height(), kRow, 1);
    look(0, 58, 2);
    EXPECT_NEAR(height(), kRow - 3, 1) << "still for small nods";
}

TEST_F(HudFollowTest, WhoLiesBackCanLookAtItToo) {
    look(0, 55, 4);
    look(0, 35, 3);
    EXPECT_NEAR(height(), 0, 3.5F) << "does not run away";
    look(14, 35, 3);
    EXPECT_NEAR(aside(), -14, 0.1F);
}

TEST_F(HudFollowTest, SettlesWithSomeoneWhoLiesDifferentlyNow) {
    look(0, 70, 4);
    look(0, 30, 60);
    EXPECT_LT(height(), kRow + 13);
}

TEST_F(HudFollowTest, GoesDownAgainWithSomeoneWhoGetsUp) {
    look(0, 55, 4);
    look(0, 0, 2.5F);
    EXPECT_NEAR(height(), kRow, 0.5F);
}

TEST_F(HudFollowTest, WhoLiesFromTheBeginningHasItAtOnce) {
    follow_ = {};
    look(0, 70, 0.1F);
    EXPECT_NEAR(height(), kRow, 0.1F);
}

TEST_F(HudFollowTest, WhoLooksAtTheirFeetDoesNotLoseIt) {
    look(0, -70, 2);
    EXPECT_GT(height(), 0);
    EXPECT_LT(height(), 10);
}

TEST_F(HudFollowTest, TurnsTheShortWayRound) {
    look(170, 0, 3);
    fastest_ = 0;
    look(-170, 0, 3);
    EXPECT_NEAR(aside(), 0, 0.5F);
    EXPECT_LT(fastest_, 2.0F) << "20 degrees, not 340";
}

}  // namespace
}  // namespace vw::client
