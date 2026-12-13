#include <VWBot/Behaviours/AnyBehaviour.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace vw::bot {
namespace {

constexpr float kStep = 1.0F / 30.0F;

/// The furthest from the start a behaviour gets in ten minutes.
float furthest(AnyBehaviour behaviour) {
    float x = 0;
    float z = 0;
    float result = 0;
    for (int i = 0; i < 10 * 60 * 30; ++i) {
        behaviour.is_at({x, 0, z});
        const auto offset = behaviour.step(kStep);
        x += offset.x();
        z += offset.z();
        result = std::max(result, std::hypot(x, z));
    }
    return result;
}

TEST(AnyBehaviourTest, HonestBotsMoveButStayNearby) {
    for (std::uint32_t number = 0; number < 5; ++number) {
        const auto wandered = furthest(AnyBehaviour::named("wander", number));
        EXPECT_GT(wandered, 5.0F);
        EXPECT_LE(wandered, WanderBehaviour::kMaxDistanceMetres + 0.01F);
        EXPECT_NEAR(furthest(AnyBehaviour::named("circle", number)),
                    2.0F * (3.0F + static_cast<float>(number)), 0.1F);
    }
    EXPECT_EQ(furthest(AnyBehaviour::named("stand", 0)), 0.0F);
    EXPECT_NEAR(furthest(AnyBehaviour::named("travel", 1)) / 12'000.0F, 1.0F, 0.01F);
}

TEST(AnyBehaviourTest, OnlyTheCheaterBreaksRules) {
    EXPECT_TRUE(AnyBehaviour::named("teleport", 0).breaks_rules());
    for (std::uint32_t number = 0; number < 6; ++number) {
        EXPECT_FALSE(AnyBehaviour::named("mixed", number).breaks_rules());
    }
    EXPECT_THROW(static_cast<void>(AnyBehaviour::named("fly", 0)), std::invalid_argument);
}

}  // namespace
}  // namespace vw::bot
