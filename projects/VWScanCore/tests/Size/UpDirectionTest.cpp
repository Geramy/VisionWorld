#include <VWScanCore/Size/UpDirection.hpp>

#include <VWShared/Avatar/Rotation.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <vector>

namespace vw::scan {
namespace {

using avatar::Rotation;
using avatar::Vector3;

constexpr Rotation kTilted{0.18257419F, 0.36514837F, 0.5477226F, 0.73029674F};

/// Looks inwards and down from a circle, with the head leaning a little to alternating sides.
std::vector<PicturePair> walk_round(float part_of_circle, float lean) {
    std::vector<PicturePair> pairs;
    for (int i = 0; i < 24; ++i) {
        const float turn = part_of_circle * 6.2831853F * static_cast<float>(i) / 24.0F;
        const Vector3 along{-std::sin(turn), i % 2 == 0 ? lean : -lean, std::cos(turn)};
        const Vector3 up{-0.5F * std::cos(turn), 0.87F, -0.5F * std::sin(turn)};
        pairs.push_back({.left = {}, .right = kTilted.turn(along) * 0.06F,
                         .picture_up = kTilted.turn(up), .lens_distance = 0.06F});
    }
    return pairs;
}

float cosine_to_truth(const Vector3& up) {
    const Vector3 truth = kTilted.turn({0.0F, 1.0F, 0.0F});
    return up.x * truth.x + up.y * truth.y + up.z * truth.z;
}

TEST(UpDirectionTest, ComesFromTheLensesOfAWalkRoundAThing) {
    const auto up = find_up(walk_round(1.0F, 0.05F));
    ASSERT_TRUE(up);
    EXPECT_GT(cosine_to_truth(*up), 0.999F);
}

TEST(UpDirectionTest, NeedsOnlyAQuarterOfTheCircle) {
    const auto up = find_up(walk_round(0.25F, 0.0F));
    ASSERT_TRUE(up);
    EXPECT_GT(cosine_to_truth(*up), 0.999F);
}

TEST(UpDirectionTest, SaysNothingForPicturesFromOneSide) {
    EXPECT_FALSE(find_up(walk_round(0.0F, 0.0F)));
    EXPECT_FALSE(find_up({}));
}

}  // namespace
}  // namespace vw::scan
