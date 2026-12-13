#include <VWClientCore/World/Whereabouts.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

namespace vw::client {
namespace {

constexpr float kFrame = 1.0F / 90.0F;

AvatarSnapshot news_of(std::uint32_t visit, std::int32_t sector) {
    return {.visit = visit, .tick_rate_hz = 30, .start = {sector, 0, wire::Vec3{1, 2, 3}},
            .avatars = {}};
}

class WhereaboutsTest : public testing::Test {
protected:
    WhereaboutsTest() {
        here_.hear(news_of(1, 5));
        for (auto frame = 0; frame < 90; ++frame) {
            static_cast<void>(here_.advance(false, true, kFrame));
        }
        static_cast<void>(here_.take_news());
    }

    Whereabouts here_{wire::WorldPosition{0, 0, wire::Vec3{512, 0, 512}}};
};

TEST_F(WhereaboutsTest, BeginsWhereTheServerLetThemIn) {
    EXPECT_EQ(here_.visit(), 1U);
    EXPECT_EQ(here_.scene().origin().sector_x(), 5);
    EXPECT_EQ(height_of(here_.scene().origin()), 0.0F) << "heights in the scene are those of the world";
}

TEST_F(WhereaboutsTest, ShowsTheOtherPlaceOnlyOnceItIsDark) {
    here_.hear(news_of(2, 9));
    EXPECT_FALSE(here_.advance(false, true, kFrame));
    EXPECT_EQ(here_.scene().origin().sector_x(), 5);
    EXPECT_FALSE(here_.take_news()) << "these people are elsewhere";

    int frames = 1;
    while (!here_.advance(false, true, kFrame)) {
        ASSERT_LT(++frames, 90);
    }
    EXPECT_EQ(here_.visit(), 2U);
    EXPECT_EQ(here_.scene().origin().sector_x(), 9);
    EXPECT_TRUE(here_.take_news());
}

TEST_F(WhereaboutsTest, ClearsPeopleAwayWhenTheConnectionIsLost) {
    here_.hear({.visit = 2});
    EXPECT_FALSE(here_.advance(false, true, kFrame));
    EXPECT_TRUE(here_.take_news());
    EXPECT_FALSE(here_.journey().is_under_way());
}

}  // namespace
}  // namespace vw::client
