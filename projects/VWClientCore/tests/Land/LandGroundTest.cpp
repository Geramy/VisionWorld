#include <VWClientCore/Land/LandGround.hpp>

#include "HillyLand.hpp"

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(LandGroundTest, CountsFromWhereThePlayerEntered) {
    const wire::WorldPosition origin{0, 0, wire::Vec3{100, 3, 50}};
    const LandGround ground{{1, origin, HillyLand::chunks(2, 1)}};
    const auto land = HillyLand::chunks(2, 1);
    // Across the edge of the chunk.
    for (const auto x : {10.4F, 27.9F, 28.0F, 28.1F, 60.0F}) {
        const auto expected = land.height_at({0, 0, wire::Vec3{100 + x, 0, 45.5F}});
        EXPECT_NEAR(ground.at(x, -4.5F).height, *expected - 3.0F, 1e-3F) << x;
    }
    EXPECT_FLOAT_EQ(ground.sea_level(), kSeaLevelMetres - 3.0F);
}

TEST(LandGroundTest, KnowsWhichWayItClimbs) {
    const LandGround ground{{1, {}, HillyLand::chunks(2, 1)}};
    const auto here = ground.at(60.0F, 60.0F);
    EXPECT_FLOAT_EQ(here.rise_x, (ground.at(61, 60).height - ground.at(59, 60).height) / 2);
    EXPECT_FLOAT_EQ(here.rise_z, (ground.at(60, 61).height - ground.at(60, 59).height) / 2);
}

TEST(LandGroundTest, KnowsWhereNoLandHasArrived) {
    const LandGround ground{{1, {}, HillyLand::chunks(1, 1)}};
    EXPECT_TRUE(ground.at(127.9F, 5.0F).is_known);
    EXPECT_FALSE(ground.at(128.1F, 5.0F).is_known);
    EXPECT_FALSE(LandGround{}.at(0, 0).is_known);

    EXPECT_TRUE(ground.land().reaches(60.0F, 60.0F, 30.0F));
    EXPECT_FALSE(ground.land().reaches(110.0F, 60.0F, 30.0F));
    EXPECT_FALSE(ground.land().reaches(60.0F, 10.0F, 30.0F));
}

}  // namespace
}  // namespace vw::client
