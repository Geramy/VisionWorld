#include <VWShared/Things/ThingTurn.hpp>

#include <gtest/gtest.h>

#include <limits>
#include <numbers>

namespace vw::things {
namespace {

TEST(ThingTurnTest, AThingIsNotTurnedAtFirst) {
    EXPECT_EQ(ThingTurn{}.rotation(), avatar::Rotation{});
    EXPECT_TRUE(ThingTurn{}.is_valid());
}

TEST(ThingTurnTest, KeepsWhatWasWrittenDown) {
    for (int degrees = -720; degrees <= 720; degrees += 7) {
        const auto turn = ThingTurn::about_up(static_cast<float>(degrees) *
                                              std::numbers::pi_v<float> / 180.0F);
        EXPECT_TRUE(turn.is_valid()) << degrees;
        EXPECT_EQ(ThingTurn::of(turn.rotation()), turn) << degrees;
    }
}

TEST(ThingTurnTest, OppositeNumbersAreTheSameTurn) {
    const avatar::Rotation rotation{.x = 0.5F, .y = -0.5F, .z = 0.5F, .w = 0.5F};
    const avatar::Rotation opposite{.x = -0.5F, .y = 0.5F, .z = -0.5F, .w = -0.5F};

    EXPECT_EQ(ThingTurn::of(rotation), ThingTurn::of(opposite));
}

TEST(ThingTurnTest, TurnsToTheLeftAboutTheUprightAxis) {
    const auto turned =
        ThingTurn::about_up(std::numbers::pi_v<float> / 2.0F).rotation().turn({0.0F, 0.0F, -1.0F});

    EXPECT_NEAR(turned.x, -1.0F, 1.0e-4F);
    EXPECT_NEAR(turned.z, 0.0F, 1.0e-4F);
}

TEST(ThingTurnTest, SomethingWithoutDirectionTurnsNothing) {
    const auto nothing = std::numeric_limits<float>::quiet_NaN();

    EXPECT_EQ(ThingTurn::of({0.0F, 0.0F, 0.0F, 0.0F}), ThingTurn{});
    EXPECT_EQ(ThingTurn::of({nothing, 0.0F, 0.0F, 1.0F}), ThingTurn{});
    EXPECT_FALSE((ThingTurn{.x = 0, .y = 0, .z = 0, .w = 0}.is_valid()));
    EXPECT_FALSE((ThingTurn{.x = 0, .y = 0, .z = 0, .w = -32'767}.is_valid()));
}

}  // namespace
}  // namespace vw::things
