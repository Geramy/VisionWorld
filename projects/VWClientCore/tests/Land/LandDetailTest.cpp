#include <VWClientCore/Land/LandDetail.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(LandDetailTest, MeasuresToTheNearestPartOfTheChunk) {
    EXPECT_FLOAT_EQ(LandDetail::distance_to_chunk(64, 100), 0.0F);
    EXPECT_FLOAT_EQ(LandDetail::distance_to_chunk(-30, 64), 30.0F);
    EXPECT_FLOAT_EQ(LandDetail::distance_to_chunk(131, 132), 5.0F);
}

TEST(LandDetailTest, IsFinestUnderfoot) {
    EXPECT_EQ(LandDetail::level_at(0), 0U);
    EXPECT_EQ(LandDetail::level_at(100), 1U);
    EXPECT_EQ(LandDetail::level_at(400), LandMesh::kLevels - 1);
}

}  // namespace
}  // namespace vw::client
