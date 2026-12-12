#include <VWClientCore/Map/MapView.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

const wire::WorldPosition kHere{-1, 0, wire::Vec3{1000, 0, 10}};

TEST(MapViewTest, NorthIsUpAndPlacesGoOverTheEdgesOfSectors) {
    const MapView view{kHere, 1'000.0F};
    const auto north_east = view.place_at({0.5F, 0.5F});
    EXPECT_EQ(north_east.sector_x(), 0);
    EXPECT_EQ(north_east.sector_z(), -1);
    EXPECT_NEAR(north_east.local().x(), 476.0F, 0.1F);
    EXPECT_NEAR(north_east.local().z(), 534.0F, 0.1F);
}

TEST(MapViewTest, TheLensFindsWhatPlaceAtNames) {
    const MapView view{kHere, 5'000.0F};
    const wire::WorldPosition origin{3, -2, wire::Vec3{1, 0, 2}};
    const MapPoint point{-0.3F, 0.7F};
    const auto place = offset_between(origin, view.place_at(point));
    const auto found = view.lens(origin).to_map({place.x(), place.z()});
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
    EXPECT_EQ(length(offset_between(view.middle(), kHere)), 0.0F);
    view.zoom(1'000.0F);
    EXPECT_FLOAT_EQ(view.reach(), MapView::kNearestMetres);
    view.zoom(0.0001F);
    EXPECT_FLOAT_EQ(view.reach(), MapView::kFurthestMetres);
}

}  // namespace
}  // namespace vw::client
