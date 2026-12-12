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

TEST(DetailLevelTest, FewerAreFineAsTheViewFills) {
    const auto few = DetailLimits::with_in_view(10.0F);
    const auto full = DetailLimits::with_in_view(256.0F);
    EXPECT_EQ(DetailLevel::at(3.0F, 9, few), 0U);
    EXPECT_EQ(DetailLevel::at(3.0F, 9, full), 1U);
    EXPECT_EQ(DetailLevel::at(3.0F, 0, full), 0U);
    auto last = few;
    for (float people = 10.0F; people < 256.0F; people += 1.0F) {
        const auto limits = DetailLimits::with_in_view(people);
        for (std::size_t level = 0; level < limits.most_people.size(); ++level) {
            EXPECT_LE(limits.most_people[level], last.most_people[level]) << people;
            EXPECT_GE(limits.most_people[level] + 8, last.most_people[level]) << people;
        }
        last = limits;
    }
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
