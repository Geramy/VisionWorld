#include <VWClientCore/Import/PreviewPose.hpp>

#include <gtest/gtest.h>

#include <numbers>

namespace vw::client {
namespace {

constexpr float kQuarter = std::numbers::pi_v<float> / 2;

/// 2 wide, 4 deep and 1 high where z is up, with a corner at the origin.
const PreviewFacts kFacts{.low = {0, 0, 0}, .high = {2, 4, 1}};

void expect_near(const avatar::Vector3& a, const avatar::Vector3& b) {
    EXPECT_NEAR(a.x, b.x, 1e-5F);
    EXPECT_NEAR(a.y, b.y, 1e-5F);
    EXPECT_NEAR(a.z, b.z, 1e-5F);
}

TEST(PreviewPoseTest, StandsOnTheMiddleOfItsUnderside) {
    const PreviewPose pose{.scale = 0.5F};
    expect_near(pose.size(kFacts), {1.0F, 2.0F, 0.5F});
    expect_near(pose.from_file(kFacts, {1.0F, 0.0F, 0.5F}), {0, 0, 0});
    expect_near(pose.from_file(kFacts, {2.0F, 4.0F, 1.0F}), {0.5F, 2.0F, 0.25F});
}

TEST(PreviewPoseTest, StandsUpWhatHasZUp) {
    const PreviewPose pose{.is_tipped = true};
    expect_near(pose.size(kFacts), {2.0F, 1.0F, 4.0F});
    expect_near(pose.from_file(kFacts, {1.0F, 2.0F, 0.0F}), {0, 0, 0});
    expect_near(pose.from_file(kFacts, {1.0F, 4.0F, 1.0F}), {0, 1.0F, -2.0F});
}

TEST(PreviewPoseTest, IsMetWhereItIsAlsoAfterATurn) {
    PreviewPose pose{.is_tipped = true};
    EXPECT_NEAR(pose.meets(kFacts, {0, 0.5F, 10}, {0, 0, -1}, 0.0F), 8.0F, 1e-4F);
    EXPECT_LT(pose.meets(kFacts, {1.5F, 0.5F, 10}, {0, 0, -1}, 0.0F), 0.0F);
    pose.yaw = kQuarter;
    EXPECT_NEAR(pose.meets(kFacts, {1.5F, 0.5F, 10}, {0, 0, -1}, 0.0F), 9.0F, 1e-4F);
    EXPECT_LT(pose.meets(kFacts, {0, 0.5F, 10}, {0, 0, 1}, 0.0F), 0.0F) << "it is behind";
    EXPECT_LT(pose.meets(kFacts, {0, 1.2F, 10}, {0, 0, -1}, 0.1F), 0.0F);
    EXPECT_GT(pose.meets(kFacts, {0, 1.2F, 10}, {0, 0, -1}, 0.3F), 0.0F);
}

}  // namespace
}  // namespace vw::client
