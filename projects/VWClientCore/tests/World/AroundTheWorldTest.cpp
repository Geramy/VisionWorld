#include "Cities.hpp"

#include <VWClientCore/World/Whereabouts.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace vw::client {
namespace {

/// How far somebody ends up from where they began, who goes straight on once around the world.
struct Round {
    double metres_off = 0.0;
    double highest_up = 0.0;
    double lowest_up = 0.0;
    int scenes = 0;
};

Round go_around(const wire::WorldPosition& start, float yaw) {
    constexpr float kStep = 8.0F;
    const auto circle = 2.0 * std::numbers::pi * globe::Ball::kRadiusMetres;
    Whereabouts whereabouts{start};
    PlayerStance here{};
    Round round;
    const auto walk = [&](float metres) {
        here.x -= std::sin(yaw) * metres;
        here.z -= std::cos(yaw) * metres;
        // The ground falls away from the flat scene under their feet.
        if (const auto move = whereabouts.follow(here)) {
            const auto there = (*move)(wire::Vec3{here.x, 0, here.z});
            here.x = there.x();
            here.z = there.z();
            ++round.scenes;
            const auto up = whereabouts.scene().frame().up().y;
            round.highest_up = std::max(round.highest_up, up);
            round.lowest_up = std::min(round.lowest_up, up);
        }
    };
    const auto steps = static_cast<long>(circle / double{kStep});
    for (long i = 0; i < steps; ++i) {
        walk(kStep);
    }
    walk(static_cast<float>(circle - static_cast<double>(steps) * double{kStep}));
    round.metres_off = metres_between(whereabouts.scene().at({here.x, 0, here.z}), start);
    return round;
}

TEST(AroundTheWorldTest, StraightOnNorthLeadsOverBothPolesAndHome) {
    const auto round = go_around(kCities.place(0, 0, {512, 0, 512}), 0.0F);
    EXPECT_GT(round.highest_up, 0.999999);
    EXPECT_LT(round.lowest_up, -0.999999);
    EXPECT_GT(round.scenes, 200'000);
    EXPECT_LT(round.metres_off, 1.0) << "after 9,048 km";
}

TEST(AroundTheWorldTest, StraightOnInAnyDirectionLeadsHome) {
    const auto round = go_around(kCities.place(300, -700, {100, 0, 900}), 1.234F);
    EXPECT_LT(round.metres_off, 1.0);
}

}  // namespace
}  // namespace vw::client
