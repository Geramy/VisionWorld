#include <VWServer/Weather/WeatherStation.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::server {
namespace {

constexpr std::uint16_t kTicksPerSecond = 30;
constexpr double kStart = 1'796'000'000.0;

double metres_between(double a, double b) {
    return std::abs(std::remainder(a - b, CloudWeather::kDriftPeriodMetres));
}

TEST(WeatherStationTest, AChangeOfWindMovesNoCloud) {
    WeatherStation station{CloudWeather::standard_at(kStart), kTicksPerSecond};
    CloudWeather gale;
    gale.cover = 0.9F;
    gale.layers[0].wind_x = -30.0F;
    station.turn_to(gale, 10);

    auto before = station.at(0);
    int told = 0;
    for (std::uint32_t tick = 1; tick <= 20 * kTicksPerSecond; ++tick) {
        if (const auto change = station.step(tick)) {
            ++told;
            EXPECT_EQ(change->server_tick(), tick + WeatherStation::kNoticeSeconds * kTicksPerSecond);
            EXPECT_TRUE(change->weather().is_valid());
        }
        const auto now = station.at(tick);
        EXPECT_LT(metres_between(now.layers[0].drift_x, before.layers[0].drift_x),
                  1.01 * 30.0 / kTicksPerSecond);
        EXPECT_LE(std::abs(now.cover - before.cover), 0.05F);
        before = now;
    }
    EXPECT_EQ(told, 10);
    EXPECT_EQ(station.forecast().size(), 1U);
    EXPECT_FLOAT_EQ(before.layers[0].wind_x, -30.0F);
    EXPECT_FLOAT_EQ(before.cover, 0.9F);
    EXPECT_EQ(before.seed, CloudWeather{}.seed);
}

TEST(WeatherStationTest, StaysExactForWeeks) {
    WeatherStation station{CloudWeather::standard_at(kStart), kTicksPerSecond};
    constexpr std::uint32_t kSeconds = 60 * 24 * 60 * 60;
    static_cast<void>(station.step(kSeconds * kTicksPerSecond));
    const auto here = station.at(kSeconds * kTicksPerSecond);
    const auto alone = CloudWeather::standard_at(kStart + kSeconds);
    for (std::size_t i = 0; i < CloudWeather::kLayers; ++i) {
        EXPECT_LT(metres_between(here.layers[i].drift_x, alone.layers[i].drift_x), 0.01);
        EXPECT_LT(metres_between(here.layers[i].drift_z, alone.layers[i].drift_z), 0.01);
    }
}

}  // namespace
}  // namespace vw::server
