#include <VWClientCore/Welcome/FirstSteps.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using Step = FirstSteps::Step;

TEST(FirstStepsTest, SaysNothingToThoseWhoDidNotAsk) {
    FirstSteps steps;
    steps.advance(100.0F, true, 10.0);
    EXPECT_EQ(steps.step(), Step::None);
}

TEST(FirstStepsTest, GoesOnAfterAFewMetresAndTheMenu) {
    FirstSteps steps;
    steps.begin();
    steps.advance(50.0F, false, 10.0);
    EXPECT_EQ(steps.step(), Step::Walk);
    steps.advance(53.0F, false, 12.0);
    EXPECT_EQ(steps.step(), Step::Walk);
    steps.advance(54.5F, false, 13.0);
    EXPECT_EQ(steps.step(), Step::OpenMenu);
    steps.advance(54.5F, true, 15.0);
    EXPECT_EQ(steps.step(), Step::OpenMenu);
    steps.advance(54.5F, false, 20.0);
    EXPECT_EQ(steps.step(), Step::Done);
    steps.advance(54.5F, false, 25.5);
    EXPECT_EQ(steps.step(), Step::None);
}

TEST(FirstStepsTest, LeavesOutTheMenuForThoseWhoFoundIt) {
    FirstSteps steps;
    steps.begin();
    steps.advance(0.0F, true, 1.0);
    EXPECT_EQ(steps.step(), Step::Walk);
    steps.advance(5.0F, false, 4.0);
    EXPECT_EQ(steps.step(), Step::Done);
}

TEST(FirstStepsTest, GivesUpOnThoseWhoDoSomethingElse) {
    FirstSteps steps;
    steps.begin();
    steps.advance(0.0F, false, 0.0);
    steps.advance(0.0F, false, 46.0);
    EXPECT_EQ(steps.step(), Step::OpenMenu);
    steps.advance(0.0F, false, 92.0);
    EXPECT_EQ(steps.step(), Step::None);
}

}  // namespace
}  // namespace vw::client
