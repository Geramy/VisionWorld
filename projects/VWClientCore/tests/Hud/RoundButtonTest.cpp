#include <VWClientCore/Hud/RoundButton.hpp>

#include <VWClientCore/Options/HoldStill.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>
#include <utility>

namespace vw::client {
namespace {

constexpr float kFrame = 0.01F;

class RoundButtonTest : public testing::Test {
protected:
    /// A pinch while looking `right` metres beside the middle of the map.
    static Pinch pinch(std::uint32_t number, float right, float hand = 0.0F) {
        const Ray ray{wire::Vec3{0, 0, 0}, wire::Vec3{right, 0, -1}};
        return {.number = number, .x = hand, .ray = ray};
    }

    RoundButton::Press hold(const HeldPinches& held, float seconds) {
        pinches_.update(held);
        auto press = RoundButton::Press::None;
        for (auto passed = 0.0F; passed < seconds; passed += kFrame) {
            if (const auto now = button_.update(pinches_, map_, kFrame);
                now != RoundButton::Press::None) {
                EXPECT_EQ(press, RoundButton::Press::None) << "only once";
                press = now;
            }
        }
        return press;
    }

    RoundButton::Press let_go() { return hold({.walking = {}, .other = {}}, kFrame); }

    std::optional<RoundTarget> map_ =
        RoundTarget{wire::Vec3{0, 0, -1}, wire::Vec3{0.1F, 0, 0}, wire::Vec3{0, 0.1F, 0}};
    PinchClaims pinches_;
    RoundButton button_;
};

TEST_F(RoundButtonTest, AQuickPinchCountsWhenItEnds) {
    EXPECT_EQ(hold({.walking = {}, .other = pinch(1, 0)}, 0.2F), RoundButton::Press::None);
    EXPECT_FALSE(pinches_.unclaimed().other) << "the menu must not see it";
    EXPECT_TRUE(button_.is_pressed());
    EXPECT_GT(button_.progress(), 0.0F);
    EXPECT_EQ(let_go(), RoundButton::Press::Quick);
    EXPECT_EQ(button_.progress(), 0.0F);
    EXPECT_EQ(let_go(), RoundButton::Press::None);
}

TEST_F(RoundButtonTest, AlsoTheHandThatWalksCanPinchIt) {
    auto walking = pinch(1, 0.12F);
    walking.use = PinchUse::Moves;
    static_cast<void>(hold({.walking = walking, .other = {}}, 0.1F));
    EXPECT_FALSE(pinches_.unclaimed().walking) << "nobody walks with it";
    EXPECT_EQ(let_go(), RoundButton::Press::Quick);
}

TEST_F(RoundButtonTest, TheHandThatWalksPressesBrieflyAndWalksWhenHeld) {
    auto held = pinch(1, 0);
    held.use = PinchUse::Moves;
    static_cast<void>(hold({.walking = held, .other = {}}, RoundButton::kWalkersSeconds - 0.05F));
    EXPECT_FALSE(pinches_.unclaimed().walking);
    EXPECT_EQ(let_go(), RoundButton::Press::Quick);
    held.number = 2;
    EXPECT_EQ(hold({.walking = held, .other = {}}, 1.0F), RoundButton::Press::None);
    EXPECT_TRUE(pinches_.unclaimed().walking) << "free to walk";
    EXPECT_EQ(button_.ignored(), RoundButton::Ignored::No) << "told once, long ago";
    EXPECT_FALSE(button_.is_pressed());
    EXPECT_EQ(let_go(), RoundButton::Press::None);
}

TEST_F(RoundButtonTest, ALongPinchCountsOnceAndStaysWithTheMap) {
    const HeldPinches held{.walking = {}, .other = pinch(1, 0)};
    EXPECT_EQ(hold(held, HoldStill::kHoldSeconds + 1.0F), RoundButton::Press::Long);
    EXPECT_FALSE(button_.is_pressed());
    EXPECT_FALSE(pinches_.unclaimed().other) << "until it ends";
    EXPECT_EQ(let_go(), RoundButton::Press::None);
}

TEST_F(RoundButtonTest, AHandThatMovesAwayDoesNothing) {
    static_cast<void>(hold({.walking = {}, .other = pinch(1, 0)}, 0.1F));
    EXPECT_EQ(hold({.walking = {}, .other = pinch(1, 0, 0.1F)}, 1.0F), RoundButton::Press::None);
    EXPECT_FALSE(pinches_.unclaimed().other);
    EXPECT_EQ(let_go(), RoundButton::Press::None);
}

TEST_F(RoundButtonTest, SaysOnceWhyAPinchDidNothing) {
    const auto frame = [&](const HeldPinches& held) {
        pinches_.update(held);
        EXPECT_EQ(button_.update(pinches_, map_, kFrame), RoundButton::Press::None);
        return button_.ignored();
    };
    EXPECT_EQ(frame({.walking = {}, .other = pinch(1, 0)}), RoundButton::Ignored::No);
    EXPECT_EQ(frame({.walking = {}, .other = pinch(1, 0, 0.1F)}), RoundButton::Ignored::HandMoved);
    EXPECT_EQ(frame({.walking = {}, .other = pinch(1, 0, 0.1F)}), RoundButton::Ignored::No);
    EXPECT_EQ(frame({.walking = {}, .other = pinch(2, 0)}), RoundButton::Ignored::No);
    map_.reset();
    EXPECT_EQ(frame({.walking = {}, .other = pinch(2, 0)}), RoundButton::Ignored::ButtonWentAway);
}

TEST_F(RoundButtonTest, WhatTheHeadsetLitUpIsMeant) {
    map_->area = 7;
    auto held = pinch(1, 0.3F);
    held.area = 7;
    static_cast<void>(hold({.walking = {}, .other = held}, 0.1F));
    EXPECT_EQ(let_go(), RoundButton::Press::Quick) << "though the ray went past it";
    auto other = pinch(2, 0);
    other.area = 8;
    static_cast<void>(hold({.walking = {}, .other = other}, 0.1F));
    EXPECT_TRUE(pinches_.unclaimed().other) << "though the ray went through it";
    static_cast<void>(let_go());
    static_cast<void>(hold({.walking = {}, .other = pinch(3, 0)}, 0.1F));
    EXPECT_EQ(let_go(), RoundButton::Press::Quick) << "without a name the ray counts";
}

TEST_F(RoundButtonTest, LeavesPinchesBesideTheMapAlone) {
    const HeldPinches held{.walking = pinch(1, 0.3F), .other = pinch(2, -0.3F)};
    EXPECT_EQ(hold(held, 0.1F), RoundButton::Press::None);
    EXPECT_TRUE(pinches_.unclaimed().walking && pinches_.unclaimed().other);
    EXPECT_EQ(let_go(), RoundButton::Press::None);
}

TEST_F(RoundButtonTest, APinchThatBeganBeforeTheMapWasThereStaysFree) {
    const auto map = std::exchange(map_, std::nullopt);
    const HeldPinches held{.walking = pinch(1, 0), .other = {}};
    static_cast<void>(hold(held, 0.1F));
    map_ = map;
    EXPECT_EQ(hold(held, 0.1F), RoundButton::Press::None);
    EXPECT_TRUE(pinches_.unclaimed().walking);
}

TEST_F(RoundButtonTest, NothingHappensWhenItIsHiddenDuringThePinch) {
    static_cast<void>(hold({.walking = {}, .other = pinch(1, 0)}, 0.1F));
    map_.reset();
    EXPECT_EQ(let_go(), RoundButton::Press::None);
    EXPECT_FALSE(button_.is_pressed());
}

TEST_F(RoundButtonTest, ALookBetweenTwoMeansTheNearerOne) {
    // Their rims are 3 cm apart.
    const RoundTarget other{wire::Vec3{0.23F, 0, -1}, wire::Vec3{0.1F, 0, 0}, wire::Vec3{0, 0.1F, 0}};
    const auto is_this = [&](std::uint32_t number, float right) {
        pinches_.update({.walking = {}, .other = pinch(number, right)});
        static_cast<void>(button_.update(pinches_, map_, kFrame, {&other, 1}));
        const auto is_pressed = button_.is_pressed();
        static_cast<void>(let_go());
        return is_pressed;
    };
    EXPECT_TRUE(is_this(1, 0.11F));
    EXPECT_FALSE(is_this(2, 0.12F));
    EXPECT_FALSE(is_this(3, 0.14F));
}

}  // namespace
}  // namespace vw::client
