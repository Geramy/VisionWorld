#include <VWBot/Crowd/Showcase.hpp>

#include <VWBot/Behaviours/AnyBehaviour.hpp>

#include <gtest/gtest.h>

#include <cmath>
#include <set>
#include <string>

namespace vw::bot {
namespace {

constexpr float kStep = 1.0F / 30.0F;

TEST(ShowcaseTest, EverybodyIsThereOnceInEachSetOfClothes) {
    std::set<std::string> names;
    for (std::uint32_t number = 0; number < Showcase::kBots; ++number) {
        names.insert(Showcase::name(*Showcase::look(number)));
    }
    EXPECT_EQ(names.size(), 16U);
    EXPECT_TRUE(names.contains("ada"));
    EXPECT_TRUE(names.contains("hugo.beach"));
    EXPECT_FALSE(Showcase::look(Showcase::kBots));
}

TEST(ShowcaseTest, StandsBesideTheMiddleWithRoomBetweenAndLooksAtIt) {
    for (std::uint32_t a = 0; a < Showcase::kBots; ++a) {
        const auto place = Showcase::spot(a);
        const auto metres = std::hypot(place.x(), place.z());
        EXPECT_GE(metres, 6.0F);
        EXPECT_LE(metres, 9.0F);
        // A yaw of 0 looks to the north, which is -z.
        EXPECT_NEAR(place.x() - metres * std::sin(Showcase::yaw(a)), 0.0F, 0.001F);
        EXPECT_NEAR(place.z() - metres * std::cos(Showcase::yaw(a)), 0.0F, 0.001F);
        for (std::uint32_t b = 0; b < a; ++b) {
            const auto other = Showcase::spot(b);
            EXPECT_GT(std::hypot(place.x() - other.x(), place.z() - other.z()), 1.3F) << a << " and " << b;
        }
    }
}

TEST(ShowcaseTest, TheyGoThereAndStayAndTheOthersKeepAway) {
    for (std::uint32_t number = 0; number < 24; ++number) {
        auto behaviour = AnyBehaviour::named("show", number);
        EXPECT_TRUE(behaviour.is_around_start());
        auto x = 0.5F;
        auto z = -1.0F;
        for (int i = 0; i < 5 * 60 * 30; ++i) {
            behaviour.is_at({x, 0, z});
            const auto step = behaviour.step(kStep);
            x += step.x();
            z += step.z();
            if (number < Showcase::kBots && i > 15 * 30) {
                ASSERT_LT(std::hypot(x - Showcase::spot(number).x(), z - Showcase::spot(number).z()), 0.11F);
                ASSERT_TRUE(behaviour.yaw());
            } else if (number >= Showcase::kBots && i > 60 * 30) {
                ASSERT_GT(std::hypot(x, z), Showcase::kClearMetres - 0.1F) << number;
            }
        }
    }
}

}  // namespace
}  // namespace vw::bot
