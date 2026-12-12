#include <VWClientCore/Weather/ReceivedWeather.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

CloudWeather wind(float metres_per_second, double drift) {
    CloudWeather weather;
    weather.layers[0] = {.drift_x = drift, .wind_x = metres_per_second};
    return weather;
}

TEST(ReceivedWeatherTest, GoesOnByItselfAndTurnsWhenAChangeHolds) {
    ReceivedWeather weather;
    EXPECT_FALSE(weather.at(0, 30));
    weather.take({300, wind(10, 50)});
    weather.take({600, wind(20, 150)});
    EXPECT_DOUBLE_EQ(weather.at(330, 30)->layers[0].drift_x, 60.0);
    EXPECT_NEAR(weather.at(599.9, 30)->layers[0].drift_x, 150.0, 0.1);
    EXPECT_NEAR(weather.at(600.1, 30)->layers[0].drift_x, 150.0, 0.1);
    EXPECT_DOUBLE_EQ(weather.at(630, 30)->layers[0].drift_x, 170.0);
    EXPECT_DOUBLE_EQ(weather.at(270, 30)->layers[0].drift_x, 40.0) << "just before it was told";
}

}  // namespace
}  // namespace vw::client
