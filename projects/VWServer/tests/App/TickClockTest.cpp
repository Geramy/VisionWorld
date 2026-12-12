#include <VWServer/App/TickClock.hpp>

#include <gtest/gtest.h>

namespace vw::server {
namespace {

using namespace std::chrono_literals;

constexpr TimePoint kStart{};

TEST(TickClockTest, TakesOneSecondOfStepsInOneSecond) {
    TickClock clock{30, kStart};
    std::uint32_t steps = 0;
    for (auto now = kStart; now <= kStart + 1s; now += 1ms) {
        steps += clock.take_due_steps(now);
    }
    EXPECT_EQ(steps, 30U);
}

TEST(TickClockTest, CatchesUpAfterAShortDelayButNotALongOne) {
    TickClock clock{10, kStart};
    EXPECT_EQ(clock.take_due_steps(kStart + 99ms), 0U);
    EXPECT_EQ(clock.take_due_steps(kStart + 350ms), 3U);
    EXPECT_EQ(clock.take_due_steps(kStart + 10s), TickClock::kMaxStepsAtOnce);
    EXPECT_EQ(clock.take_due_steps(kStart + 10s), 0U);
    EXPECT_EQ(clock.next_step_at(), kStart + 10100ms);
}

}  // namespace
}  // namespace vw::server
