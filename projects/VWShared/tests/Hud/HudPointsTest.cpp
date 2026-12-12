#include <VWShared/Hud/HudPoints.hpp>

#include <gtest/gtest.h>

namespace vw {
namespace {

TEST(HudPointsTest, EveryPointIsFoundByItsName) {
    for (std::size_t index = 0; index < HudPoints::kCount; ++index) {
        const auto point = static_cast<HudPoint>(index);
        EXPECT_EQ(HudPoints::named(HudPoints::name_of(point)), point);
    }
    EXPECT_EQ(HudPoints::name_of(HudPoint::TopRight), "top_right");
    EXPECT_EQ(HudPoints::name_of(HudPoint::BottomRight), "bottom_right");
    EXPECT_EQ(HudPoints::name_of(HudPoint::Left), "left");
}

TEST(HudPointsTest, OtherNamesAreNone) {
    for (const auto* name : {"", "center", "Top_Left", "top_left ", "left_hand"}) {
        EXPECT_FALSE(HudPoints::named(name)) << name;
    }
}

}  // namespace
}  // namespace vw
