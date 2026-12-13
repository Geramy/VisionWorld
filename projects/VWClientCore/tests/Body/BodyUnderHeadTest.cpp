#include <VWClientCore/Body/BodyUnderHead.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using body::degrees;

constexpr float kFrame = 1.0F / 90.0F;

class BodyUnderHeadTest : public testing::Test {
protected:
    BodyUnderHeadTest() { look(0.0F, 0.1F); }

    /// Looks `yaw` to the left for a while.
    void look(float yaw, float seconds) {
        head_.turn = body::about_y(yaw);
        wait(seconds);
    }
    void wait(float seconds, std::optional<float> walks = std::nullopt) {
        for (auto left = seconds; left > 0.0F; left -= kFrame) {
            body_.advance({.head = head_, .usual_eyes = 1.6F, .walks_towards = walks, .seconds = kFrame});
        }
    }
    [[nodiscard]] float yaw() const { return body_.stance().yaw; }

    BodyUnderHead body_;
    BodyUnderHead::Head head_{.eyes = {1.0F, 1.6F, 2.0F}, .turn = {}};
};

TEST_F(BodyUnderHeadTest, GlanceToTheSideLeavesTheBody) {
    look(degrees(40.0F), 1.0F);
    EXPECT_NEAR(yaw(), 0.0F, 0.01F);
    const auto tracked = body_.body(head_, {}, 0.0F);
    const auto ahead = tracked.head.turn({0.0F, 0.0F, 1.0F});
    EXPECT_NEAR(std::atan2(ahead.x, ahead.z), degrees(40.0F), 0.01F);
}

TEST_F(BodyUnderHeadTest, LongLookAndALargeOneTakeTheBodyAlong) {
    look(degrees(40.0F), 4.0F);
    EXPECT_NEAR(yaw(), degrees(40.0F), degrees(6.0F));
    look(degrees(130.0F), 1.2F);
    EXPECT_NEAR(yaw(), degrees(130.0F), degrees(6.0F));
}

TEST_F(BodyUnderHeadTest, WalkingTurnsTheBodyWhereItGoes) {
    head_.turn = body::about_y(degrees(30.0F));
    wait(1.5F, 0.0F);
    EXPECT_NEAR(yaw(), 0.0F, 0.02F);
    // Backwards, they go on looking ahead.
    wait(1.5F, degrees(200.0F));
    EXPECT_NEAR(yaw(), degrees(20.0F), 0.02F);
}

TEST_F(BodyUnderHeadTest, BowLeavesTheFeet) {
    const auto before = body_.stance();
    for (int frame = 0; frame < 180; ++frame) {
        const auto share = std::min(static_cast<float>(frame) / 60.0F, 1.0F);
        head_.eyes = {1.0F, 1.6F - 0.25F * share, 2.0F - 0.42F * share};
        head_.turn = body::about_x(-0.7F * share);
        wait(kFrame);
    }
    const auto after = body_.stance();
    EXPECT_LT(std::hypot(after.x - before.x, after.z - before.z), 0.04F);
    const auto tracked = body_.body(head_, {}, 0.0F);
    EXPECT_GT(tracked.eyes.z, 0.4F);
    EXPECT_NEAR(tracked.eyes.x, 0.0F, 0.01F);
}

TEST_F(BodyUnderHeadTest, RealStepTakesTheBodyAlong) {
    for (int frame = 0; frame < 90; ++frame) {
        head_.eyes.x += 0.8F * kFrame;
        wait(kFrame);
    }
    const auto way = head_.eyes.x - body_.stance().x;
    EXPECT_LT(way, 0.2F);
    wait(4.0F);
    EXPECT_LT(head_.eyes.x - body_.stance().x, 0.03F);
}

TEST_F(BodyUnderHeadTest, LiftsWhoeverSits) {
    const auto tracked = body_.body(head_, {}, 0.4F);
    EXPECT_NEAR(tracked.eyes.y, 2.0F, 0.001F);
    EXPECT_NEAR(tracked.eyes.z, 0.1F, 0.001F);
}

}  // namespace
}  // namespace vw::client
