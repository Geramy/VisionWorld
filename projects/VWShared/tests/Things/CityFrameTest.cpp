#include <VWShared/Things/CityFrame.hpp>

#include <gtest/gtest.h>

namespace vw::things {
namespace {

const auto kHere = position_of(globe::Place::above(globe::Vector{0.4, -0.2, 0.9}.normalized(), 30.0));

TEST(CityFrameTest, KnowsWhereAThingIsInTheWorld) {
    const CityFrame frame{land::CityPlace::facing_north(kHere)};
    const auto there = frame.world(ThingPlace::at({1'012, 3.5F, 12}));
    const auto way = offset_between(kHere, there);
    EXPECT_NEAR(way.x(), 500.0F, 0.01F);
    EXPECT_NEAR(way.z(), -500.0F, 0.01F);
    // The frame is flat, and the sea falls away from it.
    EXPECT_NEAR(height_of(there), 3.5F + 2 * 500.0F * 500.0F / 2 / 1.44e6F, 0.001F);
    const auto back = frame.local(there);
    EXPECT_NEAR(back.x, 1'012.0F, 1e-3F);
    EXPECT_NEAR(back.y, 3.5F, 1e-3F);
    EXPECT_NEAR(back.z, 12.0F, 1e-3F);
}

TEST(CityFrameTest, KnowsTheTileUnderSomebodyWhoFlies) {
    const CityFrame frame{land::CityPlace::facing_north(kHere)};
    EXPECT_EQ(frame.tile_under(frame.on_ground(15.9F, 0.1F, 900.0F)), (land::Tile{0, 0}));
    EXPECT_EQ(frame.tile_under(frame.on_ground(16.1F, 1'023.9F, -50.0F)), (land::Tile{1, 63}));
    EXPECT_FALSE(frame.tile_under(frame.on_ground(-0.1F, 5.0F)));
    EXPECT_FALSE(frame.tile_under(frame.on_ground(5.0F, 1'024.1F, 900.0F)));
}

}  // namespace
}  // namespace vw::things
