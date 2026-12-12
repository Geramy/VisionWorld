#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

namespace vw {
namespace {

TEST(WorldPositionTest, MeasuresAcrossASectorBorder) {
    const auto offset = offset_between({-1, 0, wire::Vec3{1023, 2, 10}}, {0, 1, wire::Vec3{1, 5, 20}});
    EXPECT_FLOAT_EQ(offset.x(), 2.0F);
    EXPECT_FLOAT_EQ(offset.y(), 3.0F);
    EXPECT_FLOAT_EQ(offset.z(), 1034.0F);
}

TEST(WorldPositionTest, MovesIntoTheRightSector) {
    const auto moved = moved_by({0, 0, wire::Vec3{1, 0, 1000}}, {-2, 5, 3000});
    EXPECT_EQ(moved.sector_x(), -1);
    EXPECT_FLOAT_EQ(moved.local().x(), 1023.0F);
    EXPECT_FLOAT_EQ(moved.local().y(), 5.0F);
    EXPECT_EQ(moved.sector_z(), 3);
    EXPECT_FLOAT_EQ(moved.local().z(), 928.0F);
}

TEST(WorldPositionTest, StaysValidWhenAStepIsTooSmallForAFloat) {
    EXPECT_TRUE(is_valid(moved_by({0, 0, wire::Vec3{0, 0, 0}}, {-1e-7F, 0, -1e-7F})));
}

TEST(WorldPositionTest, IsExactFarFromTheOrigin) {
    const wire::WorldPosition far{1'000'000, 0, wire::Vec3{100, 0, 0}};
    EXPECT_FLOAT_EQ(offset_between(far, moved_by(far, {0.25F, 0, 0})).x(), 0.25F);
}

}  // namespace
}  // namespace vw
