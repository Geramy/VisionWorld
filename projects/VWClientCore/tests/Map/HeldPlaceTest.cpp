#include <VWClientCore/Map/HeldPlace.hpp>

#include "../World/Cities.hpp"

#include <VWClientCore/Map/MapLook.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <numbers>

namespace vw::client {
namespace {

constexpr float kReach = MapLook::kReachMetres;
const wire::WorldPosition kHere = kCities.place(0, 0, {1'000, 0, 100});
/// Straight ahead, a metre away, and 0.2 m in radius.
const RoundTarget kMap{{0, 0, -1}, {0.2F, 0, 0}, {0, 0.2F, 0}};

/// From the player's eyes to a spot of the map, in its radii.
Ray look_at(float right, float up) {
    const wire::Vec3 to{right * 0.2F, up * 0.2F, -1};
    const auto far = length(to);
    return {{0, 0, 0}, {to.x() / far, to.y() / far, to.z() / far}};
}

wire::Vec3 from_here(const HeldPlace& held) {
    return offset_between(kHere, held.place);
}

TEST(HeldPlaceTest, TheSmallMapTurnsWithThePlayer) {
    const auto north = HeldPlace::on_small(kMap, look_at(0.5F, 0), false, kHere, 0, {});
    EXPECT_NEAR(from_here(north).x(), kReach / 2, 0.1F) << "east";
    EXPECT_NEAR(from_here(north).z(), 0, 0.1F);
    EXPECT_FALSE(north.is_on_large_map);

    constexpr auto kWest = std::numbers::pi_v<float> / 2;
    const auto west = HeldPlace::on_small(kMap, look_at(0.5F, 0), false, kHere, kWest, {});
    EXPECT_NEAR(from_here(west).x(), 0, 0.1F);
    EXPECT_NEAR(from_here(west).z(), -kReach / 2, 0.1F) << "right of west is north";
}

TEST(HeldPlaceTest, ALookBesideTheSmallMapMeansItsRim) {
    const auto held = HeldPlace::on_small(kMap, look_at(0, 1.2F), false, kHere, 0, {});
    EXPECT_NEAR(from_here(held).z(), -kReach, 0.1F);
    EXPECT_NEAR(held.spot.up, 1, 1e-4F);
}

TEST(HeldPlaceTest, TheButtonStandsForThePlayersOwnPlace) {
    const auto held = HeldPlace::on_small(kMap, look_at(0.5F, 0), true, kHere, 0, kHere);
    EXPECT_NEAR(length(from_here(held)), 0, 1e-3F);
    EXPECT_FALSE(held.is_on_mark) << "the button shows no marks";
}

TEST(HeldPlaceTest, KnowsWhenItIsOnTheMark) {
    const MapView view{kHere, 1'000};
    const auto mark = moved_by(kHere, {500, 30, 0});
    const auto on_it = HeldPlace::on_large(kMap, {0.55F, 0}, view, mark);
    EXPECT_TRUE(on_it.is_on_large_map);
    EXPECT_TRUE(on_it.is_on_mark);
    EXPECT_NEAR(from_here(on_it).x(), 550, 0.1F) << "still the place that they looked at";
    EXPECT_FALSE(HeldPlace::on_large(kMap, {0.6F, 0}, view, mark).is_on_mark);
    EXPECT_FALSE(HeldPlace::on_large(kMap, {0.5F, 0}, view, {}).is_on_mark);
}

}  // namespace
}  // namespace vw::client
