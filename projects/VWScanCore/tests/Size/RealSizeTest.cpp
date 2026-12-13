#include <VWScanCore/Size/RealSize.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace vw::scan {
namespace {

PicturePair pair_with_gap(float gap) {
    return {.left = {1.0F, 2.0F, 3.0F}, .right = {1.0F, 2.0F, 3.0F + gap}, .lens_distance = 0.064F};
}

TEST(RealSizeTest, ComparesTheLensesWithTheModel) {
    const std::vector<PicturePair> pairs(8, pair_with_gap(0.032F));
    const auto size = find_real_size(pairs);
    ASSERT_TRUE(size);
    EXPECT_NEAR(size->metres_per_unit, 2.0F, 1e-4F);
    EXPECT_EQ(size->pairs, 8U);
}

TEST(RealSizeTest, IsNotMisledByAFewWrongPlaces) {
    std::vector<PicturePair> pairs(8, pair_with_gap(0.032F));
    pairs.push_back(pair_with_gap(3.0F));
    pairs.push_back(pair_with_gap(0.0F));
    pairs.push_back(pair_with_gap(0.001F));
    const auto size = find_real_size(pairs);
    ASSERT_TRUE(size);
    EXPECT_NEAR(size->metres_per_unit, 2.0F, 1e-4F);
}

TEST(RealSizeTest, SaysNothingWhenItCannotKnow) {
    EXPECT_FALSE(find_real_size({}));
    EXPECT_FALSE(find_real_size(std::vector<PicturePair>(4, pair_with_gap(0.032F))));
    std::vector<PicturePair> different;
    for (int i = 1; i < 20; ++i) {
        different.push_back(pair_with_gap(0.01F * static_cast<float>(i)));
    }
    EXPECT_FALSE(find_real_size(different));
    std::vector<PicturePair> without_lenses(8, pair_with_gap(0.032F));
    for (PicturePair& pair : without_lenses) {
        pair.lens_distance = 0.0F;
    }
    EXPECT_FALSE(find_real_size(without_lenses));
}

}  // namespace
}  // namespace vw::scan
