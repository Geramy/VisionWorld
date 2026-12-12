#include <VWClientCore/Body/DetailLevel.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

TEST(DetailLevelTest, FollowsTheDistances) {
    EXPECT_EQ(DetailLevel::at(1.0F, 0), 0U);
    EXPECT_EQ(DetailLevel::at(8.0F, 0), 1U);
    EXPECT_EQ(DetailLevel::at(30.0F, 0), 2U);
    EXPECT_EQ(DetailLevel::at(100.0F, 0), 3U);
}

TEST(DetailLevelTest, OnlySoManyAreFineInADenseCrowd) {
    EXPECT_EQ(DetailLevel::at(1.0F, 10), 1U);
    EXPECT_EQ(DetailLevel::at(1.0F, 50), 2U);
}

TEST(DetailLevelTest, DoesNotFlickerBetweenTwo) {
    EXPECT_EQ(DetailLevel::next(0, 4.1F, 0), 0U);
    EXPECT_EQ(DetailLevel::next(1, 3.9F, 0), 1U);
    EXPECT_EQ(DetailLevel::next(0, 10.5F, 0), 1U);
    EXPECT_EQ(DetailLevel::next(3, 2.0F, 0), 0U);
    EXPECT_EQ(DetailLevel::next(0, 1.0F, 11), 0U);
    EXPECT_EQ(DetailLevel::next(1, 1.0F, 9), 1U);
    EXPECT_EQ(DetailLevel::next(1, 1.0F, 5), 0U);
}

}  // namespace
}  // namespace vw::client
