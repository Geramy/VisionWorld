#include <VWClientCore/Body/PersonalSpace.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

using Size = PersonalSpace::Size;

/// Two faces that touch have about this between one's eyes and the other's middle.
constexpr float kFacesTouch = 0.25F;

TEST(PersonalSpaceTest, PeopleAreGoneBeforeFacesTouchAndWholeAtArmsLength) {
    constexpr PersonalSpace space{Size::Normal};
    EXPECT_EQ(space.presence_at(kFacesTouch), 0.0F);
    EXPECT_GT(space.presence_at(0.6F), 0.0F);
    EXPECT_LT(space.presence_at(0.6F), 1.0F);
    EXPECT_EQ(space.presence_at(0.8F), 1.0F);
}

TEST(PersonalSpaceTest, LargeKeepsPeopleFurtherOff) {
    constexpr PersonalSpace space{Size::Large};
    EXPECT_EQ(space.presence_at(0.8F), 0.0F);
    EXPECT_EQ(space.presence_at(1.4F), 1.0F);
}

TEST(PersonalSpaceTest, OffOnlyHidesTheInsideOfAHeadAndNeverMakesAGhost) {
    constexpr PersonalSpace space{Size::Off};
    EXPECT_EQ(space.presence_at(0.1F), 0.0F);
    EXPECT_EQ(space.presence_at(kFacesTouch), 1.0F);
    for (float metres = 0.0F; metres < 2.0F; metres += 0.001F) {
        const auto presence = space.presence_at(metres);
        EXPECT_TRUE(presence == 0.0F || presence == 1.0F) << metres;
    }
}

TEST(PersonalSpaceTest, NobodyIsOnlyAFewStrayPixels) {
    constexpr PersonalSpace space{Size::Normal};
    for (float metres = 0.4F; metres < 0.8F; metres += 0.001F) {
        const auto presence = space.presence_at(metres);
        EXPECT_TRUE(presence == 0.0F || presence >= 0.1F) << metres;
    }
}

TEST(PersonalSpaceTest, HandsMayComeCloserThanBodies) {
    for (const auto size : {PersonalSpace::Size::Off, PersonalSpace::Size::Normal, PersonalSpace::Size::Large}) {
        const PersonalSpace space{size};
        EXPECT_EQ(space.presence_beside(0.02F), 0.0F);
        EXPECT_GE(space.presence_beside(0.5F), space.presence_at(0.5F));
        EXPECT_EQ(space.presence_beside(1.1F), 1.0F);
    }
    EXPECT_EQ(PersonalSpace{PersonalSpace::Size::Normal}.presence_beside(0.5F), 1.0F);
}

}  // namespace
}  // namespace vw::client
