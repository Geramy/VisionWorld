#include <VWServer/Presence/ArrivalLimit.hpp>

#include <gtest/gtest.h>

namespace vw::server {
namespace {

using namespace std::chrono_literals;

/// Four arrivals in a row, then one in 10 s.
const WorldRules kRules{.connections_per_device = 2, .time_per_arrival = 10s};

TEST(ArrivalLimitTest, AllowsAFewAtOnceAndThenOneNowAndThen) {
    ArrivalLimit limit{kRules};
    const TimePoint start{1h};
    for (int i = 0; i < 4; ++i) {
        EXPECT_TRUE(limit.allows("10.0.0.2", start));
    }
    EXPECT_FALSE(limit.allows("10.0.0.2", start));
    EXPECT_FALSE(limit.allows("10.0.0.2", start + 9s));
    EXPECT_TRUE(limit.allows("10.0.0.2", start + 10s));
    EXPECT_FALSE(limit.allows("10.0.0.2", start + 11s));
}

TEST(ArrivalLimitTest, OneDeviceDoesNotUseUpTheArrivalsOfAnother) {
    ArrivalLimit limit{kRules};
    const TimePoint start{1h};
    for (int i = 0; i < 100; ++i) {
        (void)limit.allows("10.0.0.2", start);
    }
    EXPECT_TRUE(limit.allows("10.0.0.3", start));
}

TEST(ArrivalLimitTest, RefusalsDoNotMakeTheWaitLonger) {
    ArrivalLimit limit{kRules};
    TimePoint now{1h};
    int allowed = 0;
    for (int i = 0; i < 1000; ++i) {
        allowed += limit.allows("10.0.0.2", now) ? 1 : 0;
        now += 100ms;
    }
    EXPECT_EQ(allowed, 4 + 9);
}

}  // namespace
}  // namespace vw::server
