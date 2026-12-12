#include <VWClientCore/View/EyeLevel.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::client {
namespace {

constexpr float kAvatarsEyes = 1.64F;
constexpr float kFrame = 1.0F / 90.0F;

class EyeLevelTest : public testing::Test {
protected:
    /// `eyes` gives their height after some seconds.
    template <typename Height>
    void pass(float seconds, Height eyes, bool is_walking = false) {
        for (auto now = 0.0F; now < seconds; now += kFrame) {
            const auto before = level_.lift();
            level_.follow(eyes(now), is_walking, kFrame);
            largest_step_ = std::max(largest_step_, std::abs(level_.lift() - before));
        }
    }

    void pass(float seconds, float eyes, bool is_walking = false) {
        pass(seconds, [eyes](float) { return eyes; }, is_walking);
    }

    EyeLevel level_{kAvatarsEyes};
    float largest_step_ = 0.0F;
};

TEST_F(EyeLevelTest, IsRightFromTheFirstFrame) {
    level_.follow(1.18F, false, kFrame);
    EXPECT_FLOAT_EQ(1.18F + level_.lift(), kAvatarsEyes);
}

TEST_F(EyeLevelTest, MeasuresSomeoneWhoSwaysALittle) {
    pass(3.0F, [](float now) { return 1.75F + 0.005F * std::sin(now * 3.0F); });
    EXPECT_NEAR(1.75F + level_.lift(), kAvatarsEyes, 0.01F);
    EXPECT_NEAR(level_.take_measured().value(), 1.75F, 0.005F);
    EXPECT_FALSE(level_.take_measured());
}

TEST_F(EyeLevelTest, WaitsUntilTheyHaveSatDown) {
    pass(4.0F, [](float now) { return 1.70F - 0.5F * std::min(now, 1.0F); });
    EXPECT_NEAR(level_.take_measured().value(), 1.20F, 0.001F);
    EXPECT_NEAR(1.20F + level_.lift(), kAvatarsEyes, 0.01F);
}

TEST_F(EyeLevelTest, LeavesTheirOwnMovementAlone) {
    pass(5.0F, 1.70F);
    const auto lift = level_.lift();
    pass(5.0F, 0.90F);
    EXPECT_NEAR(level_.lift(), lift, 0.001F);
}

TEST_F(EyeLevelTest, MeasuresAgainGentlyWhenAsked) {
    pass(5.0F, 1.70F);
    largest_step_ = 0.0F;
    level_.measure_again();
    pass(5.0F, 1.20F);
    EXPECT_NEAR(1.20F + level_.lift(), kAvatarsEyes, 0.001F);
    EXPECT_LT(largest_step_, 0.015F);
}

TEST_F(EyeLevelTest, DoesNothingWhileTheyWalk) {
    pass(5.0F, 1.70F);
    const auto lift = level_.lift();
    level_.measure_again();
    pass(5.0F, 1.20F, true);
    EXPECT_FLOAT_EQ(level_.lift(), lift);
    pass(5.0F, 1.20F);
    EXPECT_NEAR(1.20F + level_.lift(), kAvatarsEyes, 0.001F);
}

TEST_F(EyeLevelTest, LooksFromHigherAsABiggerAvatar) {
    level_.set_scale(2.0F);
    pass(3.0F, 1.70F);
    EXPECT_NEAR(1.70F + level_.lift(), 2.0F * kAvatarsEyes, 0.001F);
}

}  // namespace
}  // namespace vw::client
