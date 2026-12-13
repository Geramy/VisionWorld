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

    void look(float yaw, float pitch, float seconds, bool is_held = false) {
        constexpr float kFrame = 1.0F / 90.0F;
        for (auto passed = 0.0F; passed < seconds; passed += kFrame) {
            const auto before = follow_.way().yaw;
            follow_.update({.yaw = yaw * kDegree, .pitch = pitch * kDegree}, kFrame, is_held);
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

    static constexpr float kRow = HudLayout::kBarPitch / kDegree;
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

TEST_F(HudFollowTest, StaysBelowTheMiddleWhereverOneLooks) {
    for (const auto pitch : {40.0F, 0.0F, -60.0F, 0.0F, 75.0F, -75.0F, -30.0F}) {
        look(0, pitch, 3);
        EXPECT_NEAR(height(), kRow, 0.5F) << pitch;
    }
}

TEST_F(HudFollowTest, NeverLeavesTheViewOnTheWay) {
    for (const auto pitch : {40.0F, -60.0F}) {
        look(0, pitch, 0.02F);
        for (int i = 0; i < 100; ++i) {
            EXPECT_GE(height(), kRow - 14.1F) << "a headset shows 50 degrees";
            EXPECT_LE(height(), kRow + 44.1F) << "and 45 upwards";
            look(0, pitch, 0.02F);
        }
    }
}

TEST_F(HudFollowTest, AHeadThatTipsDownComesAsMuchNearer) {
    for (const auto tip : {5.0F, 20.0F, 35.0F}) {
        look(0, -tip, 10);
        EXPECT_NEAR(height(), kRow + tip, 0.01F) << tip;
        look(0, 0, 2);
        EXPECT_NEAR(height(), kRow, 0.01F);
    }
    look(0, -45, 3);
    EXPECT_NEAR(height(), kRow, 0.5F) << "it comes along to the feet";
    look(0, -25, 3);
    look(0, 0, 3);
    look(0, -20, 10);
    EXPECT_NEAR(height(), kRow + 20, 0.5F) << "and after that the same holds again";
}

TEST_F(HudFollowTest, ComesBackFromLookingUpAndStopsThere) {
    look(0, 30, 3);
    EXPECT_NEAR(height(), kRow, 0.5F);
    look(0, 0, 3);
    EXPECT_NEAR(height(), kRow, 0.5F) << "not before one's face";
    look(0, 30, 3);
    look(0, -20, 5);
    EXPECT_NEAR(height(), kRow + 20, 0.5F);
}

TEST_F(HudFollowTest, TipsDownWhileItStillComesUp) {
    look(0, -60, 3);
    look(0, 0, 0.4F);
    look(0, -20, 10);
    EXPECT_GT(height(), kRow) << "no longer runs away";
}

TEST_F(HudFollowTest, TheOutermostButtonDoesNotRunAway) {
    for (const auto yaw : {7.0F, -7.0F}) {
        look(yaw, -6, 3);
        EXPECT_NEAR(aside(), -yaw, 0.01F) << "still where it was in the room";
    }
}

TEST_F(HudFollowTest, WaitsForTheHeadWhileItIsHeld) {
    look(20, kRow, 3, true);
    EXPECT_NEAR(height(), 0, 0.01F) << "the head points right at it";
    EXPECT_NEAR(aside(), -20, 0.01F);
    look(0, 0, 1, true);
    EXPECT_NEAR(height(), kRow, 0.01F);
    look(90, 0, 3, true);
    EXPECT_NEAR(aside(), 0, 0.5F) << "whoever turns around takes it along";
}

TEST_F(HudFollowTest, GoesBackSoftlyWhenItIsLetGo) {
    look(20, 0, 1, true);
    for (int i = 0; i < 300; ++i) {
        const auto before = aside();
        look(20, 0, 0.01F);
        EXPECT_LT(std::abs(aside() - before), 1.5F);
    }
    EXPECT_NEAR(aside(), 0, 0.5F);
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

TEST_F(HudFollowTest, WhoLiesFromTheBeginningHasTheirOwnLevel) {
    follow_ = {};
    look(0, 70, 0.1F);
    EXPECT_NEAR(height(), kRow, 0.1F);
    look(0, 50, 5);
    EXPECT_NEAR(height(), kRow + 20, 0.1F);
    look(0, 0, 3);
    EXPECT_NEAR(height(), kRow, 0.5F) << "they got up";
    look(0, 30, 3);
    look(0, 0, 3);
    EXPECT_NEAR(height(), kRow, 0.5F);
}

TEST_F(HudFollowTest, BeginsLevelForWhoLooksAtTheirHands) {
    follow_ = {};
    look(0, -25, 1);
    EXPECT_NEAR(height(), kRow + 25, 0.01F);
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
