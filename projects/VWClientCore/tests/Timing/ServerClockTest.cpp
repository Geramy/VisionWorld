#include <VWClientCore/Timing/ServerClock.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <random>

namespace vw::client {
namespace {

constexpr double kTicksPerSecond = 30.0;

TimePoint at(double seconds) {
    return TimePoint{std::chrono::duration_cast<Duration>(std::chrono::duration<double>(seconds))};
}

/// One player whose datagrams take `delay` seconds each way, and sometimes longer.
class Player {
public:
    Player(double delay, double step_phase) : delay_(delay), next_step_(step_phase) {}

    void run_until(double end) {
        for (; next_step_ < end; next_step_ += 1.0 / 72.0) {
            const auto now = at(next_step_);
            const auto extra = std::exponential_distribution{200.0}(random_);
            const auto tick = std::floor((next_step_ - delay_ - extra) * kTicksPerSecond);
            // The newest move that had reached the server when that tick left it.
            const auto answered = tick / kTicksPerSecond - delay_;
            while (answered_ < moves_ && sent_at_[answered_] <= answered) {
                ++answered_;
            }
            if (tick > newest_) {
                newest_ = tick;
                clock.heard_tick(static_cast<std::uint32_t>(tick), 30, now);
                if (answered_ > 0) {
                    clock.heard_move(static_cast<std::uint32_t>(answered_), now);
                }
            }
            sent_at_[moves_++] = next_step_;
            clock.sent_move(static_cast<std::uint32_t>(moves_), now);
            if (const auto shown = clock.tick_at(now)) {
                slowest_ = std::min(slowest_, *shown - last_shown_);
                fastest_ = std::max(fastest_, last_shown_ == 0.0 ? 0.0 : *shown - last_shown_);
                last_shown_ = *shown;
            }
        }
    }

    [[nodiscard]] double error_seconds(double now) const {
        return *clock.tick_at(at(now)) / kTicksPerSecond - now;
    }

    void set_delay(double delay) { delay_ = delay; }

    ServerClock clock;
    double slowest_ = 1.0;
    double fastest_ = 0.0;

private:
    double delay_;
    double next_step_;
    double newest_ = 0.0;
    double last_shown_ = 0.0;
    std::size_t moves_ = 0;
    std::size_t answered_ = 0;
    std::vector<double> sent_at_ = std::vector<double>(100'000);
    std::mt19937 random_{1};
};

TEST(ServerClockTest, KnowsNothingBeforeTheFirstTick) {
    EXPECT_FALSE(ServerClock{}.tick_at(at(5)));
}

TEST(ServerClockTest, PlayersWithDifferentDelaysAgree) {
    Player near{0.002, 100.0};
    Player far{0.150, 160.013};
    near.run_until(180);
    far.run_until(180);
    EXPECT_NEAR(near.error_seconds(180), 0.0, 0.025);
    EXPECT_NEAR(far.error_seconds(180), 0.0, 0.025);
}

TEST(ServerClockTest, SettlesSoonWhenTheFirstDatagramsWereLate) {
    Player player{0.800, 100.0};
    player.run_until(100.9);
    player.set_delay(0.010);
    player.run_until(103);
    EXPECT_NEAR(player.error_seconds(103), 0.0, 0.025);
}

TEST(ServerClockTest, NeitherJumpsNorStopsWhenTheDelayChanges) {
    Player player{0.010, 100.0};
    player.run_until(102);
    player.slowest_ = player.fastest_ = kTicksPerSecond / 72.0;
    player.run_until(120);
    player.set_delay(0.200);
    player.run_until(160);
    EXPECT_NEAR(player.error_seconds(160), 0.0, 0.025);
    player.set_delay(0.010);
    player.run_until(200);
    EXPECT_NEAR(player.error_seconds(200), 0.0, 0.025);

    constexpr auto kTicksPerStep = kTicksPerSecond / 72.0;
    EXPECT_GT(player.slowest_, 0.7 * kTicksPerStep);
    EXPECT_LT(player.fastest_, 1.3 * kTicksPerStep);
}

}  // namespace
}  // namespace vw::client
