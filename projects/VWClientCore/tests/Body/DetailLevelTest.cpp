#include <VWClientCore/Body/Crowd.hpp>
#include <VWClientCore/Body/DetailLevel.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>

namespace vw::client {
namespace {

TEST(DetailLevelTest, FollowsTheDistances) {
    constexpr auto kLevels = avatar::Skeleton::kLevels;
    for (std::size_t level = 0; level < kLevels.size(); ++level) {
        const auto metres = kLevels[level].up_to_metres;
        EXPECT_EQ(DetailLevel::at(metres * 0.99F, 0), level) << kLevels[level].name;
        EXPECT_EQ(DetailLevel::at(metres * 1.01F, 0), std::min(level + 1, kLevels.size() - 1)) << kLevels[level].name;
    }
}

TEST(DetailLevelTest, FilesOfBeforeHaveTheirPlainestOneFurthestAway) {
    for (std::size_t level = 0; level < 6; ++level) {
        EXPECT_EQ(DetailLevel::among(6, level), level);
        EXPECT_EQ(DetailLevel::among(1, level), 0U);
        EXPECT_EQ(DetailLevel::among(4, level), (std::array{0U, 1U, 1U, 2U, 2U, 3U})[level]);
    }
}

TEST(DetailLevelTest, OnlySoManyAreFineInADenseCrowd) {
    EXPECT_EQ(DetailLevel::at(1.0F, 10), 1U);
    EXPECT_EQ(DetailLevel::at(1.0F, 50), 2U);
    EXPECT_EQ(DetailLevel::at(1.0F, 60), 3U);
}

TEST(DetailLevelTest, FewerAreFineAsTheViewFills) {
    const auto few = DetailLimits::with_in_view(10.0F);
    const auto full = DetailLimits::with_in_view(256.0F);
    EXPECT_EQ(DetailLevel::at(2.0F, 9, few), 0U);
    EXPECT_EQ(DetailLevel::at(2.0F, 9, full), 1U);
    EXPECT_EQ(DetailLevel::at(2.0F, 0, full), 0U);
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

TEST(DetailLevelTest, NeverMorePeopleThanThereIsRoomForMovingFaces) {
    constexpr std::size_t kMostShaped = 72;
    const auto limits = DetailLimits{}.times(2.5F);
    EXPECT_GT(limits.most_people[0], DetailLimits{}.most_people[0]);
    // Two more may keep their level, see DetailLevel::next(), and who changes is drawn twice.
    EXPECT_LE(limits.most_people[2] + 2 + Crowd::kMostChanging, kMostShaped);
    EXPECT_EQ(DetailLimits{}.times(0.5F).most_people[0], 5U);
}

TEST(DetailLevelTest, DoesNotFlickerBetweenTwo) {
    const auto metres = avatar::Skeleton::kLevels[0].up_to_metres;
    EXPECT_EQ(DetailLevel::next(0, metres * 1.05F, 0), 0U);
    EXPECT_EQ(DetailLevel::next(1, metres * 0.95F, 0), 1U);
    EXPECT_EQ(DetailLevel::next(0, metres * 1.2F, 0), 1U);
    EXPECT_EQ(DetailLevel::next(1, metres * 0.8F, 0), 0U);
    EXPECT_EQ(DetailLevel::next(4, 1.0F, 0), 0U);
    EXPECT_EQ(DetailLevel::next(0, 1.0F, 11), 0U);
    EXPECT_EQ(DetailLevel::next(1, 1.0F, 9), 1U);
    EXPECT_EQ(DetailLevel::next(1, 1.0F, 5), 0U);
}

}  // namespace
}  // namespace vw::client
