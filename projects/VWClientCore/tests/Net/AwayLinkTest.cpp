#include <VWClientCore/Net/AwayLink.hpp>
#include <VWClientCore/Net/ReturnPause.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <optional>
#include <thread>

namespace vw::client {
namespace {

using Clock = std::chrono::steady_clock;
using std::chrono::milliseconds;
using std::chrono::seconds;

TEST(AwayLinkTest, AVisitEndsBeforeTheAppSleepsAndTheNextWaitsForItToWake) {
    AwayLink link;
    std::atomic<int> visits = 0;
    std::atomic<bool> is_open = false;
    std::jthread network{[&](const std::stop_token& stop) {
        while (!stop.stop_requested()) {
            link.wait_until_awake(stop);
            AwayLink::Stay stay{link};
            ++visits;
            is_open = true;
            while (!stop.stop_requested() && stay.may_go_on(Clock::now())) {
                std::this_thread::sleep_for(milliseconds{1});
            }
            is_open = false;
        }
    }};
    while (!is_open) {
        std::this_thread::yield();
    }
    link.sleep(seconds{10});
    EXPECT_FALSE(is_open);
    std::this_thread::sleep_for(milliseconds{50});
    EXPECT_EQ(visits, 1);
    link.wake();
    while (!is_open) {
        std::this_thread::yield();
    }
    EXPECT_EQ(visits, 2);
}

TEST(AwayLinkTest, AnAppThatStoodStillOpensEverythingAnew) {
    AwayLink link;
    AwayLink::Stay stay{link};
    stay.begin();
    const auto now = Clock::now();
    EXPECT_TRUE(stay.may_go_on(now));
    EXPECT_TRUE(stay.may_go_on(now + milliseconds{1'900}));
    EXPECT_FALSE(stay.may_go_on(now + milliseconds{3'900}));
}

TEST(AwayLinkTest, AnotherNetworkEndsTheVisitAndCutsThePauseShort) {
    AwayLink link;
    std::optional<AwayLink::Stay> stay{std::in_place, link};
    EXPECT_TRUE(stay->may_go_on(Clock::now()));
    link.renew();
    EXPECT_FALSE(stay->may_go_on(Clock::now()));
    stay.emplace(link);
    EXPECT_TRUE(stay->may_go_on(Clock::now()));

    const std::stop_source stop;
    const auto began = Clock::now();
    const std::jthread app{[&] {
        std::this_thread::sleep_for(milliseconds{50});
        link.renew();
    }};
    link.pause(stop.get_token(), seconds{30});
    EXPECT_LT(Clock::now() - began, seconds{10});
}

TEST(AwayLinkTest, AnAppThatStillDrawsIsAwake) {
    AwayLink link;
    link.sleep(milliseconds{0});
    const std::stop_source stop;
    const std::jthread drawing{[&](const std::stop_token& done) {
        while (!done.stop_requested()) {
            link.draws();
            std::this_thread::sleep_for(milliseconds{10});
        }
    }};
    const auto began = Clock::now();
    link.wait_until_awake(stop.get_token());
    EXPECT_GT(Clock::now() - began, milliseconds{900});
}

TEST(AwayLinkTest, SleepDoesNotWaitWhenThereIsNoVisit) {
    AwayLink link;
    const auto began = Clock::now();
    link.sleep(seconds{30});
    EXPECT_LT(Clock::now() - began, seconds{10});
}

TEST(ReturnPauseTest, SomebodyWhoPlayedGoesBackAtOnce) {
    ReturnPause pause;
    EXPECT_EQ(pause.after_visit(seconds{30}), milliseconds{0});
    EXPECT_EQ(pause.after_visit(seconds{1}), seconds{1});
    EXPECT_EQ(pause.after_failure(), seconds{1});
    EXPECT_EQ(pause.after_failure(), seconds{2});
    EXPECT_EQ(pause.after_busy(), seconds{5});
    EXPECT_EQ(pause.after_visit(seconds{30}), milliseconds{0});
    EXPECT_EQ(pause.after_failure(), seconds{1});
    EXPECT_EQ(pause.after_break(), milliseconds{0});
    EXPECT_EQ(pause.after_failure(), seconds{1});
}

}  // namespace
}  // namespace vw::client
