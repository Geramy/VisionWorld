#include <VWNature/Planet/Turns.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::nature {
namespace {

constexpr double kRound = 6.283185307179586;

TEST(TurnsTest, AgreesWithTheStandardLibrary) {
    for (auto i = 0; i <= 10'000; ++i) {
        const auto turn = i / 10'000.0;
        EXPECT_NEAR(turns::sine(turn), std::sin(turn * kRound), 2.0e-15) << turn;
        EXPECT_NEAR(turns::cosine(turn), std::cos(turn * kRound), 2.0e-15) << turn;
    }
}

TEST(TurnsTest, FindsTheAngleAgain) {
    for (auto i = 0; i < 10'000; ++i) {
        const auto turn = i / 10'000.0;
        EXPECT_NEAR(turns::of(3.0 * turns::sine(turn), 3.0 * turns::cosine(turn)), turn, 1.0e-15);
    }
}

TEST(TurnsTest, StaysBelowAWholeTurn) {
    EXPECT_LT(turns::of(-1.0e-300, 1.0), 1.0);
    EXPECT_EQ(turns::of(0.0, 1.0), 0.0);
    EXPECT_EQ(turns::of(0.0, 0.0), 0.0);
    EXPECT_EQ(turns::of(1.0, 0.0), 0.25);
    EXPECT_EQ(turns::of(0.0, -1.0), 0.5);
}

}  // namespace
}  // namespace vw::nature
