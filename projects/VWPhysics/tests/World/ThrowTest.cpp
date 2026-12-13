#include "TestWorld.hpp"

#include <gtest/gtest.h>

namespace vw::physics::test {
namespace {

/// The same throw in doubles and with steps so small that they are no longer noticed.
[[nodiscard]] globe::Vector exact_throw(globe::Vector place, globe::Vector speed, double seconds) {
    constexpr int kSteps = 20'000;
    const auto step = seconds / kSteps;
    for (int i = 0; i < kSteps; ++i) {
        speed = speed + globe::Ball::gravity_at(place) * (0.5 * step);
        place = place + speed * step;
        speed = speed + globe::Ball::gravity_at(place) * (0.5 * step);
    }
    return place;
}

TEST(ThrowTest, FliesAsTheBallOfThePlanetMakesIt) {
    const Field field;
    for (const double metres_per_second : {20.0, 100.0, 300.0}) {
        auto world = world_with(Waves{}, Settings{}, 1);
        const auto from = field.at(0.0, 0.0, 2.0);
        const auto speed = (field.up * 0.6 + field.east * 0.8) * metres_per_second;
        ASSERT_EQ(world.put({.card = {BodyId{1}, kBall}, .made = {}, .place = from,
                             .turn = field.turn(), .speed = Real3::from(speed),
                             .spin = {1.0F, 2.0F, 3.0F}}),
                  Refusal::None);
        // Until shortly before it lands.
        const auto seconds = metres_per_second < 30.0 ? 2 : (metres_per_second < 200.0 ? 10 : 20);
        for (int i = 0; i < seconds * kASecond; ++i) {
            world.step();
        }
        const auto expected =
            exact_throw(from.from_centre(), Real3::from(speed).wide(), seconds);
        const auto missed = world.look_at(BodyId{1})->place.from_centre() - expected;
        EXPECT_LT(missed.length(), 0.1) << metres_per_second << " m/s";
    }
}

TEST(ThrowTest, AFastBallDoesNotGoThroughTheGround) {
    const Field field;
    for (const float metres_per_second : {50.0F, 200.0F, 600.0F}) {
        auto world = world_with(Waves{4.0}, Settings{}, 1);
        const auto down = (field.up * -0.9 + field.east * 0.4).normalized();
        ASSERT_EQ(world.put({.card = {BodyId{1}, kBall}, .made = {},
                             .place = field.at(0.0, 0.0, 30.0), .turn = field.turn(),
                             .speed = Real3::from(down) * metres_per_second, .spin = {}}),
                  Refusal::None);
        for (int i = 0; i < 2 * kASecond; ++i) {
            world.step();
            const auto place = world.look_at(BodyId{1})->place;
            ASSERT_GT(place.height(), Waves{4.0}.height_at(place.up()) - 0.1)
                << metres_per_second << " m/s, step " << i;
        }
    }
}

}  // namespace
}  // namespace vw::physics::test
