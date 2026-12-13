#include "RealPlanetTest.hpp"

#include <VWNature/Planet/LocalMap.hpp>
#include <VWNature/Planet/PlanetGround.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <string>

namespace vw::nature {
namespace {

using StartsTest = RealPlanetTest;

TEST_F(StartsTest, AreAllDryAndLevel) {
    const PlanetGround ground{plan_file()};
    const auto height_at = [&](const globe::Vector& direction) {
        if (!ground.known_height(direction)) {
            ground.finish();
        }
        return double{ground.known_height(direction).value()};
    };
    constexpr auto kAroundMetres = 12;
    /// Over the sea and over the next river, so that no wave and no flood comes there.
    constexpr auto kLowestMetres = 1.5;
    /// Nobody slides or climbs on their first steps.
    constexpr auto kMostClimb = 0.2;
    auto starts = 0;
    for (const auto& place : Places::read(content(std::string{VW_NATURE_RESOURCES} + "/places.txt"))) {
        if (place.kind != Places::Kind::Start) {
            continue;
        }
        ++starts;
        const LocalMap map{place.direction};
        const auto middle = height_at(place.direction);
        for (auto x = -kAroundMetres; x <= kAroundMetres; x += 2) {
            for (auto z = -kAroundMetres; z <= kAroundMetres; z += 2) {
                const auto there = map.direction_at(x, z);
                const auto height = height_at(there);
                ASSERT_GE(height, kLowestMetres) << place.name << " at " << x << ", " << z;
                ASSERT_GE(height, ground.known_water(there).value_or(0.0) + 0.5) << place.name << " at " << x << ", " << z;
                ASSERT_NEAR(height, middle, kMostClimb * kAroundMetres) << place.name << " at " << x << ", " << z;
            }
        }
    }
    EXPECT_GE(starts, 1);
}

}  // namespace
}  // namespace vw::nature
