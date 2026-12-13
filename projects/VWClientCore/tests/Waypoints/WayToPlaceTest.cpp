#include <VWClientCore/Waypoints/WayToPlace.hpp>

#include "../World/Cities.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

const wire::WorldPosition kHere = kCities.place(0, 0, {512, 0, 512});
const wire::Vec3 kEyes{0, 2, 0};

TEST(WayToPlaceTest, IsExactNearby) {
    const Scene scene{kHere};
    const auto place = at_height(scene.at({30, 0, -40}), 5.0F);
    const auto way = WayToPlace::from(kEyes, place, scene, {});
    EXPECT_NEAR(way.x(), 30, 0.01F);
    EXPECT_NEAR(way.y(), 3, 0.01F);
    EXPECT_NEAR(way.z(), -40, 0.01F);
    EXPECT_NEAR(WayToPlace::from(kEyes, place, scene, 9.0F).y(), 7, 0.01F) << "the land is known better";
}

TEST(WayToPlaceTest, ShowsWhatLiesBehindTheHorizonOnTheHorizon) {
    const Scene scene{kHere};
    for (const auto metres : {20'000.0F, 500'000.0F, 3'000'000.0F, 4'000'000.0F}) {
        const auto place = moved_by(kHere, {0.6F * metres, 0, -0.8F * metres});
        const auto way = WayToPlace::from(kEyes, place, scene, {});
        EXPECT_NEAR(std::hypot(way.x(), way.z()), metres, 0.001F * metres);
        EXPECT_NEAR(way.x() / metres, 0.6F, 0.001F);
        EXPECT_NEAR(way.y() / metres, -0.0017F, 0.0001F) << "as deep as the sea looks from 2 m";
    }
}

TEST(WayToPlaceTest, LeadsSomewhereFromTheOtherSideOfThePlanet) {
    const Scene scene{kHere};
    const auto up = place_of(kHere).up();
    const auto way = WayToPlace::from(kEyes, position_of(globe::Place::above(up * -1.0, 0.0)), scene, {});
    EXPECT_NEAR(std::hypot(way.x(), way.z()), std::numbers::pi * 1'440'000, 100);
}

}  // namespace
}  // namespace vw::client
