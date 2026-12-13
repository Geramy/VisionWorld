#include <VWShared/Things/CityFrame.hpp>

#include <gtest/gtest.h>

namespace vw::things {
namespace {

TEST(CityFrameTest, GoesToTheWorldAndBack) {
    const CityFrame frame{{.x = -70'000, .z = 12}};
    const auto place = ThingPlace::at({1'023.5F, -12.25F, 0.125F});

    const auto world = frame.world(place);

    EXPECT_TRUE(is_valid(world));
    EXPECT_EQ(world.sector_x(), -70'000);
    EXPECT_EQ(ThingPlace::at(frame.local(world)), place);
}

TEST(CityFrameTest, MeasuresWhatLiesInTheNextCity) {
    const CityFrame frame{{.x = 4, .z = 4}};

    const auto local = frame.local({5, 3, wire::Vec3{1.0F, 2.0F, 1'000.0F}});

    EXPECT_FLOAT_EQ(local.x, 1'025.0F);
    EXPECT_FLOAT_EQ(local.y, 2.0F);
    EXPECT_FLOAT_EQ(local.z, -24.0F);
}

TEST(CityFrameTest, APlaceStaysInItsCity) {
    EXPECT_TRUE(ThingPlace::at({0.0F, 0.0F, 1'023.9F}).is_valid());
    EXPECT_FALSE(ThingPlace::at({-0.1F, 0.0F, 5.0F}).is_valid());
    EXPECT_FALSE(ThingPlace::at({5.0F, 0.0F, 1'024.0F}).is_valid());
    EXPECT_FALSE(ThingPlace::at({5.0F, 9'000.0F, 5.0F}).is_valid());
}

}  // namespace
}  // namespace vw::things
