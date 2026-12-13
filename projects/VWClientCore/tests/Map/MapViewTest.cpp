#include <VWClientCore/Map/MapView.hpp>

#include "../World/Cities.hpp"

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

const wire::WorldPosition kHere = kCities.place(-1, 0, {1000, 0, 10});

TEST(MapViewTest, NorthIsUp) {
    const MapView view{kHere, 1'000.0F};
    const auto north_east = view.place_at({0.5F, 0.5F});
    const auto way = offset_between(kHere, north_east);
    EXPECT_NEAR(way.x(), 500.0F, 0.1F);
    EXPECT_NEAR(way.z(), -500.0F, 0.1F);
}

TEST(MapViewTest, TheLensFindsWhatPlaceAtNames) {
    const MapView view{kHere, 5'000.0F};
    const Scene scene{kCities.place(3, -2, {1, 0, 2})};
    const MapPoint point{-0.3F, 0.7F};
    const auto place = scene.from(view.place_at(point));
    const auto found = view.lens(scene).to_map({place.x(), place.z()});
    EXPECT_NEAR(found.right, point.right, 1e-4F);
    EXPECT_NEAR(found.up, point.up, 1e-4F);
}

TEST(MapViewTest, PullingCarriesTheLandAlong) {
    MapView view{kHere, 2'000.0F};
    const auto held = view.place_at({0.1F, 0.2F});
    view.pull({0.3F, -0.4F});
    EXPECT_LT(length(offset_between(view.place_at({0.4F, -0.2F}), held)), 0.1F);
}

TEST(MapViewTest, ZoomsAroundTheMiddleWithinLimits) {
    MapView view{kHere, 2'000.0F};
    view.zoom(2.0F);
    EXPECT_FLOAT_EQ(view.reach(), 1'000.0F);
    EXPECT_EQ(view.middle(), kHere);
    view.zoom(1'000.0F);
    EXPECT_FLOAT_EQ(view.reach(), MapView::kNearestMetres);
    view.zoom(0.0001F);
    EXPECT_FLOAT_EQ(view.reach(), MapView::kFurthestMetres);
}

}  // namespace
}  // namespace vw::client
