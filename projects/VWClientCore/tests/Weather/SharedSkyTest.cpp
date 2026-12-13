#include <VWClientCore/Weather/SharedSky.hpp>

#include "../World/Cities.hpp"

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::client {
namespace {

constexpr double kFrameSeconds = 1.0 / 90.0;
constexpr double kNow = 1.8e9;
const wire::WorldPosition kPlace = kCities.place(3, -2, {10, 0, 20});
const auto kHere = Scene{kPlace}.begins();

/// Plays some time and returns the fastest that any cloud moved, in metres a
/// second.
double fastest_in(SharedSky& sky, double seconds) {
    auto fastest = 0.0;
    auto last = sky.pattern_x(0, kHere);
    for (auto left = seconds; left > 0.0; left -= kFrameSeconds) {
        sky.advance(kFrameSeconds);
        const auto now = sky.pattern_x(0, kHere);
        if (sky.cover() > 0.0F) {
            const auto metres = std::remainder(now - last, CloudWeather::kDriftPeriodMetres);
            fastest = std::max(fastest, std::abs(metres) / kFrameSeconds);
        }
        last = now;
    }
    return fastest;
}

TEST(SharedSkyTest, CloudsStayOverTheLandWhoeverLooks) {
    SharedSky sky{CloudWeather::standard_at(kNow)};
    const auto place = moved_by(kPlace, {1500, 0, -700});
    for (const auto& there : {Scene{kPlace}.moved_to(place), Scene{place}}) {
        const auto x = sky.pattern_x(1, there.begins()) - sky.pattern_x(1, kHere);
        const auto z = sky.pattern_z(1, there.begins()) - sky.pattern_z(1, kHere);
        EXPECT_NEAR(std::remainder(x, CloudWeather::kDriftPeriodMetres), 1500.0, 0.1);
        EXPECT_NEAR(std::remainder(z, CloudWeather::kDriftPeriodMetres), -700.0, 0.1);
    }
}

TEST(SharedSkyTest, SmallDifferencesGoUnnoticed) {
    const auto truth = CloudWeather::standard_at(kNow);
    SharedSky sky{truth};
    auto told = truth;
    told.advance(5.0);
    sky.follow(told);

    const auto wind = static_cast<double>(truth.layers[0].wind_x);
    EXPECT_LT(fastest_in(sky, 20.0), wind + SharedSky::kCatchUpMetresPerSecond + 0.1);
    EXPECT_FLOAT_EQ(sky.cover(), truth.cover);

    told.advance(20.0);
    EXPECT_NEAR(sky.shown().layers[0].drift_x, told.layers[0].drift_x, 0.5);
    EXPECT_NEAR(sky.shown().change, told.change, 1e-3);
}

TEST(SharedSkyTest, CloudsMeltAwayBeforeTheyJump) {
    SharedSky sky{CloudWeather::standard_at(kNow)};
    auto told = CloudWeather::standard_at(kNow + 3600.0);
    told.seed = 9;
    sky.follow(told);
    EXPECT_LT(fastest_in(sky, 10.0), 20.0);
    EXPECT_EQ(sky.shown().seed, 9U);
    EXPECT_FLOAT_EQ(sky.cover(), told.cover);
}

TEST(SharedSkyTest, ANewWindOnlyChangesTheSpeed) {
    SharedSky sky{CloudWeather::standard_at(kNow)};
    auto told = sky.shown();
    const auto old_wind = static_cast<double>(told.layers[0].wind_x);
    told.layers[0].wind_x = -8.0F;
    sky.follow(told);
    EXPECT_LT(fastest_in(sky, 5.0), old_wind + SharedSky::kCatchUpMetresPerSecond + 0.1);
}

}  // namespace
}  // namespace vw::client
