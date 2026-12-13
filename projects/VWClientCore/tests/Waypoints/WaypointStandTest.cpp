#include <VWClientCore/Hud/HudSpots.hpp>
#include <VWClientCore/Waypoints/WaypointStand.hpp>
#include <VWClientCore/Waypoints/WaypointWords.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

constexpr auto kDegree = HudSpots::kDegree;

float pitch_of(const wire::Vec3& way) { return std::atan2(way.y(), std::hypot(way.x(), way.z())); }

TEST(WaypointSightTest, CountsToTheLeftAndUpwards) {
    const Waypoint waypoint{.id = {WaypointKind::Start}, .name = "Start", .reach_metres = 5.0F};
    const auto sight = WaypointSight::of(waypoint, {-100, 100, 0}, 120);
    EXPECT_FLOAT_EQ(sight.yaw, std::numbers::pi_v<float> / 2);
    EXPECT_FLOAT_EQ(sight.pitch, std::numbers::pi_v<float> / 4);
    EXPECT_FLOAT_EQ(sight.metres, 120);
    EXPECT_NEAR(WaypointSight::of(waypoint, {0, 0, -10}, 10).yaw, 0, 1e-6F);
}

TEST(WaypointSightTest, KnowsAboutHowWideItsSignWillBe) {
    const auto degrees = [](const std::string& name, const std::string& city = "") {
        return WaypointSight::of({.name = name, .city = city}, {0, 0, -10}, 10).half_across / kDegree;
    };
    // As painted signs have been measured: 10 degrees and 12.6.
    EXPECT_NEAR(degrees("Your land"), 5.2F, 0.3F);
    EXPECT_NEAR(degrees("Bob", "Harbor"), 6.4F, 0.4F);
    EXPECT_FLOAT_EQ(degrees("\u00c4\u00d6\u00dc"), degrees("Bob")) << "letters and not bytes";
    EXPECT_FLOAT_EQ(degrees(std::string(40, 'x')), degrees(std::string(25, 'x'))) << "the rest is cut off";
}

TEST(WaypointStandTest, ComesNearerOnTheLineOfSight) {
    const auto stand = WaypointStand::of({3'000, 0, -4'000});
    EXPECT_FLOAT_EQ(stand.metres, 100);
    EXPECT_NEAR(stand.foot.x(), 60, 0.01F);
    EXPECT_NEAR(stand.foot.z(), -80, 0.01F);
    EXPECT_NEAR(length(stand.sign), 100, 0.01F);
}

TEST(WaypointStandTest, HangsAboveThePlaceAndAboveFaces) {
    EXPECT_NEAR(pitch_of(WaypointStand::of({0, -1, -20}).sign), 6 * kDegree, 1e-4F);
    const auto uphill = WaypointStand::of({0, 100, -100});
    EXPECT_NEAR(pitch_of(uphill.sign), 49 * kDegree, 1e-4F);
    EXPECT_NEAR(pitch_of(uphill.foot), 45 * kDegree, 1e-4F);
    EXPECT_NEAR(pitch_of(WaypointStand::of({0, -1, -20}, 2).sign), 14 * kDegree, 1e-4F) << "two levels up";
}

TEST(WaypointStandTest, StaysAwayFromTheEyes) {
    EXPECT_FLOAT_EQ(WaypointStand::of({0, 0, -0.5F}).metres, 2);
}

TEST(WaypointWordsTest, ChangeOnlyWithAWayThatMatters) {
    EXPECT_FLOAT_EQ(WaypointWords::rounded(124), 120);
    EXPECT_FLOAT_EQ(WaypointWords::rounded(1'024), 1'000);
    EXPECT_FLOAT_EQ(WaypointWords::rounded(5'149), 5'100);
    EXPECT_FLOAT_EQ(WaypointWords::rounded(22'600), 23'000);
    const Waypoint dora{.id = {WaypointKind::Friend, 4}, .name = "Dora", .city = "Riverside"};
    EXPECT_EQ(WaypointWords::place(dora, 402), WaypointWords::place(dora, 420));
    EXPECT_NE(WaypointWords::place(dora, 402), WaypointWords::place(dora, 452));
}

}  // namespace
}  // namespace vw::client
