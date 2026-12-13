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

TEST(PagePlaceTest, KnowsWhenTheSystemHasNotHungItUpYet) {
    EXPECT_FALSE(PagePlace::is_hung_up({0.18F, -0.25F, 0})) << "measured, right after it opened";
    EXPECT_TRUE(PagePlace::is_hung_up({-0.04F, 1.41F, -1.75F}));
}

TEST(PagePlaceTest, MeasuresHowFarAside) {
    constexpr float kDegree = std::numbers::pi_v<float> / 180.0F;
    const auto beside = PagePlace::of({-1.04F, 1.4F, -1.61F}, {.y = 1.5F});
    EXPECT_TRUE(beside.is_before(34 * kDegree));
    EXPECT_FALSE(beside.is_before(32 * kDegree));
    EXPECT_FALSE(PagePlace::of({0, 1.4F, 1.9F}, {.y = 1.5F}).is_before(90 * kDegree)) << "behind";
}

}  // namespace
}  // namespace vw::client
