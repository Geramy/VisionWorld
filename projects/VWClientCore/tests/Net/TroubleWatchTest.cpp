#include <VWClientCore/Net/TroubleWatch.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(TroubleWatchTest, SaysNothingWhileAllIsWell) {
    TroubleWatch watch;
    EXPECT_FALSE(watch.is_worth_telling(LinkHealth::Fine, 0.0));
    EXPECT_FALSE(watch.is_worth_telling(LinkHealth::Fine, 60.0));
}

TEST(TroubleWatchTest, SaysNothingAboutAUsualStart) {
    TroubleWatch watch;
    EXPECT_FALSE(watch.is_worth_telling(LinkHealth::Waiting, 0.0));
    EXPECT_FALSE(watch.is_worth_telling(LinkHealth::Waiting, 2.0));
    EXPECT_FALSE(watch.is_worth_telling(LinkHealth::Fine, 2.5));
    EXPECT_FALSE(watch.is_worth_telling(LinkHealth::Waiting, 5.0)) << "it counts from anew";
}

TEST(TroubleWatchTest, SpeaksUpWhenTheStartTakesLong) {
    TroubleWatch watch;
    EXPECT_FALSE(watch.is_worth_telling(LinkHealth::Waiting, 0.0));
    EXPECT_TRUE(watch.is_worth_telling(LinkHealth::Waiting, 4.0));
}

TEST(TroubleWatchTest, IgnoresAShortHiccup) {
    TroubleWatch watch;
    EXPECT_FALSE(watch.is_worth_telling(LinkHealth::Broken, 0.0));
    EXPECT_FALSE(watch.is_worth_telling(LinkHealth::Broken, 0.75));
    EXPECT_FALSE(watch.is_worth_telling(LinkHealth::Fine, 1.0));
}

TEST(TroubleWatchTest, KeepsSpeakingUntilItIsOver) {
    TroubleWatch watch;
    EXPECT_FALSE(watch.is_worth_telling(LinkHealth::Broken, 0.0));
    EXPECT_TRUE(watch.is_worth_telling(LinkHealth::Broken, 1.0));
    EXPECT_TRUE(watch.is_worth_telling(LinkHealth::Waiting, 30.0));
    EXPECT_TRUE(watch.is_worth_telling(LinkHealth::Broken, 60.0));
    EXPECT_FALSE(watch.is_worth_telling(LinkHealth::Fine, 60.25));
}

TEST(TroubleWatchTest, LeavesTimeToRead) {
    TroubleWatch watch;
    EXPECT_FALSE(watch.is_worth_telling(LinkHealth::Broken, 0.0));
    EXPECT_TRUE(watch.is_worth_telling(LinkHealth::Broken, 1.0));
    EXPECT_TRUE(watch.is_worth_telling(LinkHealth::Fine, 1.25));
    EXPECT_FALSE(watch.is_worth_telling(LinkHealth::Fine, 3.0));
}

}  // namespace
}  // namespace vw::client
