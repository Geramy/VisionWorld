#include "../World/Cities.hpp"

#include <VWClientCore/Hud/RoundButton.hpp>
#include <VWClientCore/Map/LargeMap.hpp>
#include <VWClientCore/Movement/PinchClaims.hpp>
#include <VWClientCore/Movement/PinchTracker.hpp>
#include <VWClientCore/Movement/WalkingHand.hpp>
#include <VWClientCore/Options/OptionPress.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr float kFrameSeconds = 1.0F / 90.0F;
const Ray kAhead{{0, 1.5F, 0}, {0, 0, -1}};
const Ray kAside{{0, 1.5F, 0}, {1, 0, 0}};

/// Both hands of somebody, as the system reports them.
class HandRolesTest : public testing::Test {
protected:
    void hold(Hand hand, const Ray& ray = kAhead, float x = 0.0F) {
        claims_.update(tracker_.update({.id = static_cast<int>(hand) + 1,
                                        .hand = hand,
                                        .is_held = true,
                                        .x = x,
                                        .ray = ray}));
    }
    void let_go(Hand hand) {
        claims_.update(tracker_.update({.id = static_cast<int>(hand) + 1, .hand = hand}));
    }

    [[nodiscard]] bool may_walk() const {
        const auto held = claims_.unclaimed().moving();
        return held.walking || held.other;
    }
    [[nodiscard]] bool may_click() const {
        const auto held = claims_.unclaimed().clicking();
        return held.walking || held.other;
    }

    PinchTracker tracker_{WalkingWith::Left};
    PinchClaims claims_;
    RoundTarget button_{.centre = {0, 1.5F, -1}, .right = {0.05F, 0, 0}, .up = {0, 0.05F, 0}};
};

TEST_F(HandRolesTest, TheLeftHandWalksAndTheRightOneClicks) {
    hold(Hand::Left);
    EXPECT_TRUE(may_walk());
    EXPECT_FALSE(may_click());
    let_go(Hand::Left);
    hold(Hand::Right);
    EXPECT_FALSE(may_walk());
    EXPECT_TRUE(may_click());
}

TEST_F(HandRolesTest, HandsCanBeSwapped) {
    tracker_.walk_with(WalkingWith::Right);
    hold(Hand::Right);
    EXPECT_TRUE(may_walk());
    EXPECT_FALSE(may_click());
}

TEST_F(HandRolesTest, EitherHandDoesBothAlsoWhenItIsUnknown) {
    tracker_.walk_with(WalkingWith::Either);
    for (const auto hand : {Hand::Left, Hand::Right, Hand::Unknown}) {
        hold(hand);
        EXPECT_TRUE(may_walk() && may_click());
        let_go(hand);
    }
}

TEST_F(HandRolesTest, TheVeryFirstPinchOnlyClicksUntilItIsNamed) {
    hold(Hand::Unknown);
    EXPECT_FALSE(may_walk()) << "it may be the right hand";
    EXPECT_TRUE(may_click());
    const auto named = tracker_.update({.id = 1, .hand = Hand::Left, .is_held = true});
    ASSERT_TRUE(named.walking);
    EXPECT_EQ(named.walking->use, PinchUse::Moves);
    EXPECT_FALSE(named.other);
}

TEST_F(HandRolesTest, NoHandWalksForThoseWhoWalkWithKeys) {
    tracker_.walk_with(WalkingWith::None);
    for (const auto hand : {Hand::Unknown, Hand::Left, Hand::Right}) {
        hold(hand);
        EXPECT_FALSE(may_walk());
        EXPECT_TRUE(may_click());
        let_go(hand);
    }
}

TEST_F(HandRolesTest, TwoUnknownHandsBothOnlyClick) {
    for (const auto walking_with : {WalkingWith::Left, WalkingWith::Right}) {
        tracker_.walk_with(walking_with);
        tracker_.update({.id = 8, .is_held = true});
        const auto held = tracker_.update({.id = 9, .is_held = true});
        EXPECT_TRUE(held.walking && held.other);
        EXPECT_FALSE(held.moving().walking || held.moving().other);
        tracker_.update({.id = 8});
        tracker_.update({.id = 9});
    }
}

TEST_F(HandRolesTest, AnUnknownHandThatTurnsOutToWalkBeginsAnew) {
    hold(Hand::Right);
    let_go(Hand::Right);
    const auto unknown = tracker_.update({.id = 9, .is_held = true});
    const auto known = tracker_.update({.id = 9, .hand = Hand::Left, .is_held = true});
    ASSERT_TRUE(unknown.other && known.walking);
    EXPECT_EQ(known.walking->use, PinchUse::Moves);
    EXPECT_NE(known.walking->number, unknown.other->number);
    EXPECT_FALSE(known.other);
}

TEST_F(HandRolesTest, AnUnknownHandNeverPushesOutAKnownOne) {
    hold(Hand::Left);
    hold(Hand::Right);
    const auto before = tracker_.update({.id = 3, .hand = Hand::Right, .is_held = true});
    const auto after = tracker_.update({.id = 9, .is_held = true});
    EXPECT_EQ(after.walking->number, before.walking->number);
    EXPECT_EQ(after.other->number, before.other->number);
}

TEST_F(HandRolesTest, APinchStaysWhatItWasWhenItBegan) {
    hold(Hand::Right);
    let_go(Hand::Right);
    tracker_.update({.id = 9, .hand = Hand::Unknown, .is_held = true});
    const auto known = tracker_.update({.id = 9, .hand = Hand::Right, .is_held = true});
    ASSERT_TRUE(known.other);
    EXPECT_EQ(known.other->use, PinchUse::Clicks);
    EXPECT_EQ(known.other->hand, Hand::Right);
    EXPECT_EQ(known.other->number, 2U);

    hold(Hand::Left);
    tracker_.walk_with(WalkingWith::Right);
    hold(Hand::Left);
    EXPECT_TRUE(may_walk());
}

TEST_F(HandRolesTest, WalkingGoesOnWhileTheOtherHandClicks) {
    WalkingHand walking;
    RoundButton button;
    const auto frame = [&] {
        const auto press = button.update(claims_, button_, kFrameSeconds);
        return std::pair{press, walking.choose(claims_.unclaimed().moving())};
    };
    hold(Hand::Left, kAside);
    const auto number = frame().second.value().number;
    hold(Hand::Right);
    EXPECT_EQ(frame().second.value().number, number);
    EXPECT_TRUE(button.is_pressed());
    let_go(Hand::Right);
    const auto [press, hand] = frame();
    EXPECT_EQ(press, RoundButton::Press::Quick);
    EXPECT_EQ(hand.value().number, number);
}

TEST_F(HandRolesTest, TheWalkingHandPressesAButtonShortlyAndWalksWhenHeld) {
    RoundButton button;
    hold(Hand::Left);
    EXPECT_EQ(button.update(claims_, button_, kFrameSeconds), RoundButton::Press::None);
    EXPECT_FALSE(may_walk()) << "it may still become a press";
    let_go(Hand::Left);
    EXPECT_EQ(button.update(claims_, button_, kFrameSeconds), RoundButton::Press::Quick);

    hold(Hand::Left);
    for (float now = 0.0F; now < RoundButton::kWalkersSeconds + 0.1F; now += kFrameSeconds) {
        EXPECT_EQ(button.update(claims_, button_, kFrameSeconds), RoundButton::Press::None);
    }
    EXPECT_FALSE(button.is_pressed());
    EXPECT_TRUE(may_walk());
    let_go(Hand::Left);
    EXPECT_EQ(button.update(claims_, button_, kFrameSeconds), RoundButton::Press::None);
}

TEST_F(HandRolesTest, TheWalkingHandNeitherChoosesNorClosesOptions) {
    const OptionBoard board{kAhead, 2.0F, 0.0F, OptionBoard::Side::Right, {3}};
    OptionPress press;
    press.begin(claims_);
    hold(Hand::Left, kAside);
    const auto result = press.update(claims_, board);
    EXPECT_FALSE(result.is_beside || result.chosen);
    hold(Hand::Right, kAside);
    EXPECT_TRUE(press.update(claims_, board).is_beside);
}

TEST_F(HandRolesTest, TheWalkingHandOnlyHelpsToSpreadTheLargeMap) {
    LargeMap map;
    map.open({.y = 1.5F}, kCities.place(0, 0, {}));
    hold(Hand::Left);
    map.update(claims_, kFrameSeconds);
    EXPECT_FALSE(may_walk()) << "it looks at the map";
    const auto before = map.view()->reach();
    hold(Hand::Left, kAhead, -0.3F);
    map.update(claims_, kFrameSeconds);
    EXPECT_FLOAT_EQ(map.hold().seconds, 0.0F);

    hold(Hand::Right, kAhead, 0.0F);
    map.update(claims_, kFrameSeconds);
    hold(Hand::Right, kAhead, 0.3F);
    map.update(claims_, kFrameSeconds);
    EXPECT_LT(map.view()->reach(), before);
}

TEST_F(HandRolesTest, TheWalkingHandWalksPastTheLargeMapWithoutClosingIt) {
    LargeMap map;
    map.open({.y = 1.5F}, kCities.place(0, 0, {}));
    hold(Hand::Left, kAside);
    map.update(claims_, kFrameSeconds);
    EXPECT_TRUE(may_walk());
    let_go(Hand::Left);
    map.update(claims_, kFrameSeconds);
    EXPECT_TRUE(map.is_open());

    hold(Hand::Right, kAside);
    map.update(claims_, kFrameSeconds);
    let_go(Hand::Right);
    map.update(claims_, kFrameSeconds);
    EXPECT_FALSE(map.is_open());
}

}  // namespace
}  // namespace vw::client
