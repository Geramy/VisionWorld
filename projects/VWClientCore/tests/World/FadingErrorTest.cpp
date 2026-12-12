#include <VWClientCore/World/FadingError.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::client {
namespace {

TEST(FadingErrorTest, StartsAsGivenAndEndsAtNothingWithoutAJerk) {
    constexpr float kFrameSeconds = 0.001F;
    FadingError error;
    EXPECT_EQ(error.metres().x, 0.0F);
    error.begin({0.3F, 0, 0}, {1.0F, 0, 0});
    EXPECT_FLOAT_EQ(error.metres().x, 0.3F);
    EXPECT_FLOAT_EQ(error.metres_per_second().x, 1.0F);

    for (int frame = 0; frame < 700; ++frame) {
        const auto place = error.metres().x;
        const auto speed = error.metres_per_second().x;
        error.advance(kFrameSeconds);
        const auto measured = (error.metres().x - place) / kFrameSeconds;
        EXPECT_NEAR(measured, (speed + error.metres_per_second().x) / 2.0F, 0.02F) << frame;
        EXPECT_LT(std::abs(error.metres_per_second().x - speed), 0.05F) << frame;
    }
    EXPECT_EQ(error.metres().x, 0.0F);
}

}  // namespace
}  // namespace vw::client
