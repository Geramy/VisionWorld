#include <VWClientCore/Touch/TouchDesk.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace vw::client {
namespace {

constexpr ScreenSpot kRight{700, 200};
constexpr ScreenSpot kBottomLeft{100, 350};

class TouchDeskTest : public testing::Test {
protected:
    TouchDeskTest() { eye_.fit({.width = 956, .height = 440}); }

    /// What the rest of the app sees after one more frame.
    const HeldPinches& frame() {
        seconds_ += 1.0 / 60.0;
        desk_.report(seconds_, [&](const PinchUpdate& update) { held_ = tracker_.update(update); });
        return held_;
    }
    [[nodiscard]] bool is_pinching() const { return held_.walking || held_.other; }

    ScreenEye eye_{1.6F};
    TouchDesk desk_{eye_};
    PinchTracker tracker_{WalkingWith::None};
    HeldPinches held_;
    double seconds_ = 0.0;
};

TEST_F(TouchDeskTest, TheThumbAtTheBottomLeftWalks) {
    desk_.begin(1, kBottomLeft, TouchDesk::On::View);
    desk_.move(1, {100, 280});
    frame();
    EXPECT_GT(desk_.stick().read().forward, 0.9F);
    EXPECT_FALSE(is_pinching());
    EXPECT_EQ(eye_.pose().yaw, 0.0F);
    desk_.end(1);
    EXPECT_EQ(desk_.stick().read().forward, 0.0F);
}

TEST_F(TouchDeskTest, DraggingElsewhereTurnsTheViewAndHoldsNothing) {
    desk_.begin(1, kRight, TouchDesk::On::View);
    frame();
    EXPECT_TRUE(is_pinching());
    desk_.move(1, {760, 200});
    frame();
    EXPECT_FALSE(is_pinching());
    EXPECT_GT(eye_.pose().yaw, 0.0F);
}

TEST_F(TouchDeskTest, AFingerThatKeepsStillHoldsWhatIsUnderIt) {
    const auto ray = eye_.through(kRight);
    desk_.begin(1, kRight, TouchDesk::On::View);
    for (int i = 0; i < 60; ++i) {
        desk_.move(1, {kRight.x + static_cast<float>(i % 3), kRight.y});
        frame();
    }
    ASSERT_TRUE(held_.other);
    EXPECT_EQ(held_.other->number, 1U) << "one pinch, not many";
    EXPECT_FLOAT_EQ(held_.other->ray->direction.x(), ray.direction.x());
}

TEST_F(TouchDeskTest, AThingIsPulledWithoutTurningTheView) {
    desk_.begin(1, kRight, TouchDesk::On::Thing);
    frame();
    const auto before = held_.other->x;
    desk_.move(1, {800, 200});
    frame();
    ASSERT_TRUE(held_.other);
    EXPECT_GT(held_.other->x, before);
    EXPECT_EQ(eye_.pose().yaw, 0.0F);
}

TEST_F(TouchDeskTest, AThingUnderTheWalkingThumbComesFirst) {
    desk_.begin(1, kBottomLeft, TouchDesk::On::Thing);
    frame();
    EXPECT_TRUE(is_pinching());
    EXPECT_FALSE(desk_.stick().middle());
}

TEST_F(TouchDeskTest, AQuickTapIsNotLost) {
    desk_.begin(1, kRight, TouchDesk::On::Thing);
    desk_.end(1);
    frame();
    EXPECT_TRUE(is_pinching());
    frame();
    EXPECT_FALSE(is_pinching());
    frame();
    EXPECT_FALSE(is_pinching());
}

TEST_F(TouchDeskTest, ARightClickHoldsUntilOptionsCome) {
    HoldStill hold;
    desk_.begin(1, kRight, TouchDesk::On::ViewForOptions);
    desk_.end(1);
    int shown = 0;
    for (int i = 0; i < 60; ++i) {
        frame();
        shown += hold.update(held_.other, false, 1.0F / 60.0F) ? 1 : 0;
    }
    EXPECT_EQ(shown, 1);
    EXPECT_FALSE(is_pinching());
}

TEST_F(TouchDeskTest, TwoFingersOnAThingAreTwoHands) {
    desk_.begin(1, {600, 200}, TouchDesk::On::Thing);
    desk_.begin(2, {800, 200}, TouchDesk::On::Thing);
    frame();
    EXPECT_TRUE(held_.walking && held_.other);
    desk_.end(1);
    frame();
    EXPECT_TRUE(held_.walking) << "the second finger goes on";
    EXPECT_FALSE(held_.other);
}

TEST_F(TouchDeskTest, WalksAndLooksAtOnce) {
    desk_.begin(1, kBottomLeft, TouchDesk::On::View);
    desk_.begin(2, kRight, TouchDesk::On::View);
    desk_.move(1, {100, 280});
    desk_.move(2, {600, 200});
    EXPECT_GT(desk_.stick().read().forward, 0.9F);
    EXPECT_LT(eye_.pose().yaw, 0.0F);
}

TEST_F(TouchDeskTest, MoreFingersThanItKnowsDoNothing) {
    for (int i = 1; i <= 5; ++i) {
        desk_.begin(i, kRight, TouchDesk::On::View);
    }
    desk_.move(5, {100, 100});
    EXPECT_EQ(eye_.pose().yaw, 0.0F);
    for (int i = 1; i <= 5; ++i) {
        desk_.end(i);
    }
    frame();
    frame();
    EXPECT_FALSE(is_pinching());
}

}  // namespace
}  // namespace vw::client
