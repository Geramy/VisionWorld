#include "TestWorld.hpp"

#include <gtest/gtest.h>

namespace vw::physics::test {
namespace {

constexpr BodyId kBelow{0};
constexpr BodyId kOnTop{1};
constexpr BodyId kLift{2};

/// A box sleeps, and another one is put down on it so gently that it wakes nobody. Then it
/// sleeps too, as a group of its own.
class SleepTest : public testing::Test {
protected:
    void SetUp() override {
        put(kBelow, 0.505);
        run(3);
        ASSERT_TRUE(world_.look_at(kBelow)->is_asleep);
        put(kOnTop, 1.502);
        run(3);
        ASSERT_TRUE(world_.look_at(kBelow)->is_asleep);
        ASSERT_TRUE(world_.look_at(kOnTop)->is_asleep);
    }

    void put(BodyId body, double height) {
        ASSERT_EQ(world_.put({.card = {body, kBox},
                              .place = field_.beside(0.0, 0.0, lift_ + height),
                              .turn = field_.turn()}),
                  Refusal::None);
    }
    void run(int seconds) {
        for (int i = 0; i < seconds * kASecond; ++i) {
            world_.step();
        }
    }
    [[nodiscard]] double height_on_top() const { return world_.look_at(kOnTop)->place.height(); }

    Field field_;
    double lift_ = 0.0;
    decltype(world_with(Waves{}, Settings{}, 1)) world_ = world_with(Waves{}, Settings{}, 1);
};

TEST_F(SleepTest, NothingHangsInTheAirWhenWhatCarriesItIsPushedAway) {
    for (const auto speed : {3.0F, 12.0F}) {
        const auto kilograms = 600.0F;
        world_.push(kBelow, Real3::from(field_.east) * (kilograms * speed));
        run(3);
    }
    EXPECT_NEAR(height_on_top(), 0.5, 0.02);
}

TEST_F(SleepTest, NothingHangsInTheAirWhenWhatCarriesItIsTakenAway) {
    world_.remove(kBelow);
    run(3);
    EXPECT_NEAR(height_on_top(), 0.5, 0.02);
}

TEST_F(SleepTest, NothingHangsInTheAirWhenWhatCarriesItIsPutElsewhere) {
    world_.correct(kBelow, field_.beside(5.0, 0.0, 0.5), field_.turn(), {}, {});
    run(3);
    EXPECT_NEAR(height_on_top(), 0.5, 0.02);
}

/// The lift goes away from under both of them faster than they fall.
TEST(LiftTest, ATowerFollowsALiftThatGoesDown) {
    const Field field;
    auto world = world_with(Waves{}, Settings{}, 1);
    const BodyKind plate{.shape = kUnitBox, .material = kWood, .motion = Motion::Led,
                         .scale = {3.0F, 1.0F, 3.0F}};
    ASSERT_EQ(world.put({.card = {kLift, kBox}, .made = plate,
                         .place = field.beside(0.0, 0.0, 9.5), .turn = field.turn()}),
              Refusal::None);
    const auto run = [&](int steps) {
        for (int i = 0; i < steps; ++i) {
            world.step();
        }
    };
    for (const auto& [body, height] : {std::pair{kBelow, 10.505}, {kOnTop, 11.502}}) {
        ASSERT_EQ(world.put({.card = {body, kBox}, .place = field.beside(0.0, 0.0, height),
                             .turn = field.turn()}),
                  Refusal::None);
        run(3 * kASecond);
        ASSERT_TRUE(world.look_at(body)->is_asleep);
    }
    for (int i = 1; i <= 20; ++i) {
        world.lead(kLift, field.beside(0.0, 0.0, 9.5 - 0.4 * i), field.turn());
        world.step();
    }
    run(5 * kASecond);
    EXPECT_NEAR(world.look_at(kBelow)->place.height(), 2.5, 0.02);
    EXPECT_NEAR(world.look_at(kOnTop)->place.height(), 3.5, 0.03);
}

TEST(CreepTest, ABoxThatSomebodyPushesSlowlyKeepsMoving) {
    const Field field;
    auto world = world_with(Waves{}, Settings{}, 1);
    const auto turn = field.turn();
    ASSERT_EQ(world.put({.card = {kBelow, kBox}, .place = field.beside(0.0, 0.0, 0.5), .turn = turn}),
              Refusal::None);
    BodyKind hand = *catalogue().find(kBox);
    hand.motion = Motion::Led;
    ASSERT_EQ(world.put({.card = {kLift, kBox}, .made = hand,
                         .place = field.beside(-1.01, 0.0, 0.6), .turn = turn}),
              Refusal::None);
    constexpr double kMetresPerSecond = 0.15;
    for (int i = 0; i < 20 * kASecond; ++i) {
        world.lead(kLift, field.beside(-1.01 + kMetresPerSecond * i / kASecond, 0.0, 0.6), turn);
        world.step();
    }
    const auto gone = (world.look_at(kBelow)->place - field.beside(0.0, 0.0, 0.5)).length();
    EXPECT_NEAR(gone, 20.0 * kMetresPerSecond, 0.05);
}

}  // namespace
}  // namespace vw::physics::test
