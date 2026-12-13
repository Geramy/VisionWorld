#include <VWClientCore/Land/LandDetail.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(LandDetailTest, IsFinestUnderfoot) {
    EXPECT_EQ(LandDetail::level_at(0), 0U);
    EXPECT_EQ(LandDetail::level_at(100), 1U);
    EXPECT_EQ(LandDetail::level_at(400), LandMesh::kLevels - 1);
}

}  // namespace
}  // namespace vw::client
