#include <VWPairing/Place/ClockOffset.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::pairing {
namespace {

constexpr double kAhead = 1234.5;

ClockOffset::Exchange exchange(double asked, double there, double back) {
    return {.asked = asked, .answered = asked + there + back, .glasses = asked + there + kAhead};
}

TEST(ClockOffsetTest, KnowsNothingAtFirst) {
    EXPECT_FALSE(ClockOffset{}.to_glasses(1.0));
}

TEST(ClockOffsetTest, TakesTheQuickestAnswer) {
    ClockOffset clock;
    clock.add(exchange(1.0, 0.080, 0.004));
    EXPECT_NEAR(*clock.to_glasses(0.0), kAhead + 0.038, 1e-9) << "one way was much slower";
    clock.add(exchange(2.0, 0.002, 0.003));
    clock.add(exchange(3.0, 0.003, 0.090));
    EXPECT_NEAR(*clock.to_glasses(0.0), kAhead - 0.0005, 1e-9);
    EXPECT_NEAR(clock.error(), 0.0025, 1e-9);
}

TEST(ClockOffsetTest, TheTruthIsNeverFurtherOffThanItSays) {
    ClockOffset clock;
    for (int i = 0; i < 200; ++i) {
        const auto there = 0.002 + 0.03 * std::abs(std::sin(i * 1.7));
        const auto back = 0.002 + 0.03 * std::abs(std::sin(i * 2.9));
        clock.add(exchange(i, there, back));
        EXPECT_LE(std::abs(*clock.to_glasses(0.0) - kAhead), clock.error() + 1e-9);
    }
}

TEST(ClockOffsetTest, AnAnswerBeforeTheQuestionDoesNotCount) {
    ClockOffset clock;
    clock.add({.asked = 2.0, .answered = 1.0, .glasses = 5.0});
    EXPECT_FALSE(clock.to_glasses(0.0));
}

}  // namespace
}  // namespace vw::pairing
