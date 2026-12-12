#include <VWShared/Movement/JumpArc.hpp>

#include <gtest/gtest.h>

namespace vw {
namespace {

TEST(JumpArcTest, GoesUpAndComesDown) {
    for (const auto scale : {0.1F, 1.0F, 20.0F}) {
        const auto seconds = JumpArc::seconds(scale);
        EXPECT_FLOAT_EQ(JumpArc::height_at(0.0F, scale), 0.0F);
        EXPECT_NEAR(JumpArc::height_at(seconds / 2, scale), JumpArc::height(scale), 1e-3F * scale);
        EXPECT_NEAR(JumpArc::height_at(seconds, scale), 0.0F, 1e-3F * scale);
        EXPECT_LT(JumpArc::height_at(1.5F * seconds, scale), -JumpArc::height(scale));
    }
    EXPECT_NEAR(JumpArc::seconds(1.0F), 0.78F, 0.01F);
}

}  // namespace
}  // namespace vw
