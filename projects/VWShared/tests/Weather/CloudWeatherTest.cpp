#include <VWShared/Weather/CloudWeather.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

namespace vw {
namespace {

constexpr double kNow = 1.8e9;

double apart(double a, double b, double period) {
    return std::abs(std::remainder(a - b, period));
}

TEST(CloudWeatherTest, SmallStepsForWeeksEndWhereOneBigStepDoes) {
    constexpr double kFourWeeks = 28.0 * 24 * 3600;
    constexpr double kStep = 0.4;
    auto world = CloudWeather::standard_at(kNow);
    for (std::int64_t i = 0; i < static_cast<std::int64_t>(kFourWeeks / kStep); ++i) {
        world.advance(kStep);
    }
    const auto newcomer = CloudWeather::standard_at(kNow + kFourWeeks);
    for (std::size_t i = 0; i < CloudWeather::kLayers; ++i) {
        EXPECT_LT(apart(world.layers[i].drift_x, newcomer.layers[i].drift_x,
                        CloudWeather::kDriftPeriodMetres), 0.01);
        EXPECT_LT(apart(world.layers[i].drift_z, newcomer.layers[i].drift_z,
                        CloudWeather::kDriftPeriodMetres), 0.01);
    }
    EXPECT_LT(apart(world.change, newcomer.change, CloudWeather::kChangePeriod), 1e-4);
}

TEST(CloudWeatherTest, StaysInRangeInEveryDirection) {
    auto weather = CloudWeather::standard_at(kNow);
    weather.layers[0].wind_x = -30.0F;
    for (int i = 0; i < 100'000; ++i) {
        weather.advance(1.0);
        ASSERT_GE(weather.layers[0].drift_x, 0.0);
        ASSERT_LT(weather.layers[0].drift_x, CloudWeather::kDriftPeriodMetres);
        ASSERT_GE(weather.layers[1].drift_z, 0.0);
        ASSERT_LT(weather.change, CloudWeather::kChangePeriod);
    }
}

TEST(CloudWeatherTest, ANewWindMovesNothingAtOnce) {
    auto weather = CloudWeather::standard_at(kNow);
    const auto before = weather.layers[0].drift_x;
    weather.layers[0].wind_x = -20.0F;
    weather.advance(0.01);
    EXPECT_LT(apart(weather.layers[0].drift_x, before, CloudWeather::kDriftPeriodMetres), 0.3);
}

TEST(CloudWeatherTest, RefusesNonsense) {
    const auto good = CloudWeather::standard_at(kNow);
    EXPECT_TRUE(good.is_valid());

    const auto refuses = [&](auto spoil) {
        auto bad = good;
        spoil(bad);
        return !bad.is_valid();
    };
    constexpr auto kNaN = std::numeric_limits<double>::quiet_NaN();
    EXPECT_TRUE(refuses([](auto& bad) { bad.cover = 1.5F; }));
    EXPECT_TRUE(refuses([](auto& bad) { bad.layers[1].drift_x = kNaN; }));
    EXPECT_TRUE(refuses([](auto& bad) { bad.layers[0].drift_z = -1.0; }));
    EXPECT_TRUE(refuses([](auto& bad) { bad.layers[0].wind_x = 5000.0F; }));
    EXPECT_TRUE(refuses([](auto& bad) { bad.change = 1e9; }));
    EXPECT_TRUE(refuses([](auto& bad) { bad.change_per_second = -1.0F; }));
}

}  // namespace
}  // namespace vw
