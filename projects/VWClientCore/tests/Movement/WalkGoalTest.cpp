#include <VWClientCore/Movement/WalkGoal.hpp>

#include "../World/Cities.hpp"

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::client {
namespace {

const wire::WorldPosition kOrigin = kCities.place(0, 0, {1000, 0, 5});

/// From eyes above the origin. Degrees go to the left and up.
Sightline look(float left, float up) {
    const auto yaw = body::degrees(left);
    const auto pitch = body::degrees(up);
    return {{{0, 1.6F, 0},
             {-std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)}},
            {}};
}

TEST(WalkGoalTest, IsThePlaceThatTheEyesSaw) {
    const Target ground{.abilities = {Ability::Ground}, .place = moved_by(kOrigin, {30, 4, -40})};
    const auto goal = WalkGoal::of(ground, look(0, -3), 0.0F, Scene{kOrigin});
    ASSERT_TRUE(goal.place);
    EXPECT_NEAR(goal.place->x, 30.0F, 0.001F);
    EXPECT_NEAR(goal.place->z, -40.0F, 0.001F);
    EXPECT_EQ(goal.player, PlayerId{});
}

TEST(WalkGoalTest, KnowsThePersonToWalkAfter) {
    const Target person{.abilities = {Ability::Person}, .place = kOrigin, .player = PlayerId{3}};
    EXPECT_EQ(WalkGoal::of(person, look(0, 0), 0.0F, Scene{kOrigin}).player, PlayerId{3});
}

TEST(WalkGoalTest, TheHorizonAndTheSkyAreAWay) {
    for (const auto up : {-1.0F, 8.0F, 60.0F}) {
        const auto goal = WalkGoal::of({}, look(30, up), 0.0F, Scene{kOrigin});
        EXPECT_FALSE(goal.place);
        EXPECT_NEAR(goal.yaw, body::degrees(30), 0.001F) << up;
    }
    EXPECT_FLOAT_EQ(WalkGoal::of({}, look(30, 88), 1.0F, Scene{kOrigin}).yaw, 1.0F) << "straight up";
}

}  // namespace
}  // namespace vw::client
