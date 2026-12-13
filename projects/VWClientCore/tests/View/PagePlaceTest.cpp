#include <VWClientCore/View/PagePlace.hpp>

#include <gtest/gtest.h>

#include <numbers>

namespace vw::client {
namespace {

TEST(PagePlaceTest, SeesWhatTheSystemDid) {
    const HeadPose head{.y = 1.4F};
    const auto usual = PagePlace::of({0, 1.3F, -1.61F}, head);
    EXPECT_TRUE(usual.is_in_front());
    EXPECT_EQ(usual.in_words(), "1.61 m ahead, 0.00 m to the right and 0.10 m below the eyes");
    EXPECT_FALSE(PagePlace::of({0.08F, 1.19F, 0.37F}, head).is_in_front()) << "behind a player once";
    EXPECT_FALSE(PagePlace::of({0, 0.1F, -1.6F}, head).is_in_front()) << "at their feet";
}

TEST(PagePlaceTest, CountsFromWhereTheHeadFaces) {
    const HeadPose head{.yaw = std::numbers::pi_v<float> / 2};
    const auto at = PagePlace::of({-1.5F, 0, -0.5F}, head);
    EXPECT_NEAR(at.metres_ahead, 1.5F, 1e-5F);
    EXPECT_NEAR(at.metres_right, 0.5F, 1e-5F);
    EXPECT_TRUE(at.is_in_front());
}

}  // namespace
}  // namespace vw::client
