#include <VWClientCore/Land/BareRock.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace vw::client {
namespace {

constexpr float kSea = 10.0F;

std::vector<LandVertex> level_land(float height) {
    return std::vector<LandVertex>(100, LandVertex{.height = height});
}

TEST(BareRockTest, ALowMeadowHasNone) {
    EXPECT_FALSE(BareRock::may_show(level_land(kSea + 5.0F), kSea));
}

TEST(BareRockTest, NothingHasNone) {
    EXPECT_FALSE(BareRock::may_show({}, kSea));
}

TEST(BareRockTest, OneSteepPointIsEnough) {
    auto land = level_land(kSea + 5.0F);
    // Faces up by 0.78.
    land[42].rise_z = -0.8F;
    EXPECT_TRUE(BareRock::may_show(land, kSea));
    land[42].rise_z = -0.5F;
    EXPECT_FALSE(BareRock::may_show(land, kSea));
}

TEST(BareRockTest, BothSlopesCountTogether) {
    auto land = level_land(kSea);
    land[0].rise_x = 0.6F;
    EXPECT_FALSE(BareRock::may_show(land, kSea));
    land[0].rise_z = 0.6F;
    EXPECT_TRUE(BareRock::may_show(land, kSea));
}

TEST(BareRockTest, HighLandHasSomeAlsoWhereItIsLevel) {
    EXPECT_FALSE(BareRock::may_show(level_land(kSea + 87.0F), kSea));
    EXPECT_TRUE(BareRock::may_show(level_land(kSea + 90.0F), kSea));
}

TEST(BareRockTest, ASlopeHasSomeFurtherDown) {
    auto land = level_land(kSea + 70.0F);
    EXPECT_FALSE(BareRock::may_show(land, kSea));
    // Faces up by 0.88, which counts as 18 m higher.
    land[7].rise_x = 0.55F;
    EXPECT_TRUE(BareRock::may_show(land, kSea));
}

}  // namespace
}  // namespace vw::client
