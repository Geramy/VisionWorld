#include <VWClientCore/Movement/HandHint.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

class HandHintTest : public testing::Test {
protected:
    void hold(int id, double seconds, Hand hand = Hand::Unknown) {
        tracker_.walk_with(walking_with_);
        hint_.update(tracker_.update({.id = id, .hand = hand, .is_held = true, .seconds = seconds}),
                     walking_with_, is_tracking_, seconds);
    }

    WalkingWith walking_with_ = WalkingWith::Left;
    bool is_tracking_ = false;
    PinchTracker tracker_{WalkingWith::Left};
    HandHint hint_;
};

TEST_F(HandHintTest, TellsOncePerHeldPinchWhichHandWalks) {
    hold(1, 10.0);
    hold(1, 10.4);
    EXPECT_EQ(hint_.take(), "") << "it may be a click";
    hold(1, 10.6);
    EXPECT_TRUE(hint_.take().starts_with("Walk with your left hand."));
    hold(1, 11.2);
    EXPECT_EQ(hint_.take(), "");

    walking_with_ = WalkingWith::Right;
    hold(2, 20.0);
    hold(2, 20.6);
    EXPECT_TRUE(hint_.take().starts_with("Walk with your right hand."));
}

TEST_F(HandHintTest, SpeaksOfThePermissionOnlyWhereItIsMissing) {
    hold(1, 10.0);
    hold(1, 10.6);
    EXPECT_NE(hint_.take().find("allow hand tracking"), std::string::npos);
    is_tracking_ = true;
    hold(2, 20.0);
    hold(2, 20.6);
    EXPECT_EQ(hint_.take().find("allow hand tracking"), std::string::npos);
}

TEST_F(HandHintTest, StaysSilentWhereTheHandIsKnownOrDoesNotMatter) {
    hold(1, 10.0, Hand::Right);
    hold(1, 11.0, Hand::Right);
    EXPECT_EQ(hint_.take(), "");
    for (const auto walking_with : {WalkingWith::Either, WalkingWith::None}) {
        walking_with_ = walking_with;
        hold(2, 20.0);
        hold(2, 21.0);
        EXPECT_EQ(hint_.take(), "");
        tracker_.update({.id = 2});
    }
}

}  // namespace
}  // namespace vw::client
