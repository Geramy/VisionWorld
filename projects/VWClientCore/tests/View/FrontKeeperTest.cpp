#include <VWClientCore/View/FrontKeeper.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;
constexpr float kTick = 0.1F;

HeadPose facing(float degrees) {
    return {.x = 0.3F, .y = 1.5F, .z = -0.2F, .yaw = degrees * kDegree};
}

/// Where a window opens: 1.9 m away and a little below the eyes.
wire::Vec3 before(const HeadPose& head, float aside_degrees = 0.0F) {
    const auto yaw = head.yaw + aside_degrees * kDegree;
    return {head.x - std::sin(yaw) * 1.9F, head.y - 0.1F, head.z - std::cos(yaw) * 1.9F};
}

/// With the number of degrees that the head has turned since the start, as by walking about in
/// a room or turning in a chair.
class FrontKeeperTest : public testing::TestWithParam<float> {
protected:
    /// How long it takes until it must come, or nothing.
    std::optional<float> comes_after(const wire::Vec3& middle, const HeadPose& head, float seconds,
                                     bool is_in_use = false) {
        for (auto passed = kTick; passed <= seconds; passed += kTick) {
            if (keeper_.update(middle, head, is_in_use, kTick)) {
                return passed;
            }
        }
        return std::nullopt;
    }

    FrontKeeper keeper_;
};

TEST_P(FrontKeeperTest, StaysWhereItOpenedWhileThePlayerLooksAroundOnIt) {
    const auto page = before(facing(GetParam()));
    keeper_.open();
    for (const auto look : {0.0F, 15.0F, -25.0F, 40.0F, -44.0F, 0.0F}) {
        EXPECT_FALSE(comes_after(page, facing(GetParam() + look), 3.0F)) << look;
    }
}

TEST_P(FrontKeeperTest, ComesSoonWhenItOpenedBesideThePlayer) {
    keeper_.open();
    const auto head = facing(GetParam());
    const auto waited = comes_after(before(head, 33.0F), head, 3.0F);
    ASSERT_TRUE(waited) << "as the build menu once did";
    EXPECT_LT(*waited, 0.5F);
    EXPECT_FALSE(comes_after(before(head), head, 3.0F)) << "now it is right";
}

TEST_P(FrontKeeperTest, ComesAfterAHeadThatHasTurnedAway) {
    const auto page = before(facing(GetParam()));
    keeper_.open();
    ASSERT_FALSE(comes_after(page, facing(GetParam()), 1.0F));
    for (const auto turned : {90.0F, 180.0F, 270.0F}) {
        auto keeper = keeper_;
        const auto head = facing(GetParam() + turned);
        const auto waited = comes_after(page, head, 3.0F);
        ASSERT_TRUE(waited) << turned;
        EXPECT_GE(*waited, FrontKeeper::kPatienceSeconds - kTick);
        EXPECT_LE(*waited, 1.0F);
        EXPECT_FALSE(comes_after(before(head), head, 3.0F)) << turned;
        keeper_ = keeper;
    }
}

TEST_P(FrontKeeperTest, AGlanceAsideMovesNothing) {
    const auto page = before(facing(GetParam()));
    keeper_.open();
    EXPECT_FALSE(comes_after(page, facing(GetParam()), 1.0F));
    EXPECT_FALSE(comes_after(page, facing(GetParam() + 80), 0.35F));
    EXPECT_FALSE(comes_after(page, facing(GetParam()), 1.0F));
}

INSTANTIATE_TEST_SUITE_P(AllWays, FrontKeeperTest, testing::Values(0.0F, 90.0F, 180.0F, 270.0F));

TEST_F(FrontKeeperTest, WaitsUntilTheHeadRests) {
    const auto page = before(facing(0));
    EXPECT_FALSE(comes_after(page, facing(0), 1.0F));
    for (auto yaw = 0.0F; yaw < 360.0F * 4; yaw += 12.0F) {
        EXPECT_FALSE(keeper_.update(page, facing(yaw), false, kTick)) << yaw;
    }
}

TEST_F(FrontKeeperTest, StaysWhileSomebodyUsesOrMovesIt) {
    auto page = before(facing(0));
    EXPECT_FALSE(comes_after(page, facing(0), 1.0F));
    EXPECT_FALSE(comes_after(page, facing(90), 5.0F, true)) << "a hand or a keyboard";
    for (auto i = 0; i < 50; ++i) {
        page = {page.x() + 0.02F, page.y(), page.z()};
        EXPECT_FALSE(keeper_.update(page, facing(90), false, kTick)) << "by its bar";
    }
    EXPECT_TRUE(comes_after(page, facing(90), 3.0F));
}

TEST_F(FrontKeeperTest, StaysWhereThePlayerMovedItWithinTheirView) {
    EXPECT_FALSE(comes_after(before(facing(0)), facing(0), 1.0F));
    EXPECT_FALSE(comes_after(before(facing(0), 38), facing(0), 20.0F));
}

TEST_F(FrontKeeperTest, ComesAfterAPlayerWhoWalkedAwayInTheirRoom) {
    const auto page = before(facing(0));
    EXPECT_FALSE(comes_after(page, facing(0), 1.0F));
    auto past_it = facing(0);
    past_it.z -= 2.5F;
    EXPECT_TRUE(comes_after(page, past_it, 3.0F));
}

TEST_F(FrontKeeperTest, DoesNotHopForeverWhenComingDoesNotHelp) {
    const auto page = before(facing(0));
    auto came = 0;
    for (auto i = 0; i < 600; ++i) {
        came += keeper_.update(page, facing(120), false, kTick) ? 1 : 0;
    }
    EXPECT_EQ(came, FrontKeeper::kTries);
    EXPECT_FALSE(comes_after(page, facing(0), 1.0F));
    EXPECT_TRUE(comes_after(page, facing(120), 3.0F)) << "the player has seen it in between";
}

}  // namespace
}  // namespace vw::client
