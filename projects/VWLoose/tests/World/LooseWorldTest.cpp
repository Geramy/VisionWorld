#include "LevelLand.hpp"

#include <VWLoose/World/LooseWorld.hpp>
#include <VWPhysics/Water/IWater.hpp>
#include <VWShared/Globe/LocalFrame.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <optional>

namespace vw::loose::test {
namespace {

constexpr PlayerId kAda{70};
constexpr PlayerId kBen{50};
constexpr physics::BodyId kThing{1};

/// Three metres of water on the level land.
class Flood : public physics::IWater<Flood> {
public:
    static constexpr physics::PartId kId{40};

private:
    friend class physics::IWater<Flood>;
    [[nodiscard]] std::optional<physics::WaterHere> do_water_at(const globe::Place& place) const {
        return physics::WaterHere{.metres_over = static_cast<float>(3.0 - place.height()),
                                  .up = physics::Real3::from(place.up())};
    }
};

class LooseWorldTest : public testing::Test {
protected:
    /// Metres to the right, up and back from some place on the planet.
    [[nodiscard]] globe::Place at(double x, double y, double z) const {
        return frame_.at({x, y, z});
    }
    [[nodiscard]] globe::Vector where(physics::BodyId thing = kThing) const {
        return frame_.from(world_.look_at(thing)->place);
    }
    void put(LooseKind kind, double x, double y, double z, physics::BodyId id = kThing) {
        ASSERT_EQ(world_.put({.card = {id, LooseCatalogue::number(kind)}, .place = at(x, y, z)}),
                  physics::Refusal::None);
    }
    [[nodiscard]] physics::Pull to(double x, double y, double z, double speed_x = 0.0,
                                   double speed_y = 0.0) const {
        physics::Pull pull;
        pull.place = at(x, y, z);
        pull.speed = physics::Real3::from(frame_.turn_to({speed_x, speed_y, 0.0}));
        return pull;
    }
    void stand(PlayerId who, double x, double z = 0.0) { world_.stand(who, at(x, 0.0, z)); }
    void wait(int ticks) {
        for (int i = 0; i < ticks; ++i) {
            world_.tick();
        }
    }

    globe::LocalFrame frame_ =
        globe::LocalFrame::facing_north(globe::Place::above(globe::Vector{0.36, 0.48, 0.8}, 0.0));
    LooseWorld<LevelLand> world_{LevelLand{}};
};

TEST_F(LooseWorldTest, SomebodyTakesABallCarriesItAndThrowsIt) {
    put(LooseKind::Ball, 0.5, 0.11, 0.0);
    stand(kAda, 0.0);
    ASSERT_TRUE(world_.take(kAda, Hand::Right, kThing));
    for (int i = 0; i < 30; ++i) {
        stand(kAda, 0.0);
        world_.wish(kAda, Hand::Right, to(0.3, 1.0, 0.0));
        world_.tick();
    }
    EXPECT_NEAR(where().x, 0.3, 0.01);
    EXPECT_NEAR(where().y, 1.0, 0.01);
    for (int i = 1; i <= 6; ++i) {
        const auto seconds = i / 30.0;
        stand(kAda, 0.0);
        world_.wish(kAda, Hand::Right, to(0.3 + 4.0 * seconds, 1.0 + 3.0 * seconds, 0.0, 4.0, 3.0));
        world_.tick();
    }
    world_.let_go(kAda, Hand::Right);
    EXPECT_EQ(world_.hold_of(kThing), nullptr);
    const auto from = where();
    wait(15);
    // Half a second in the air.
    EXPECT_NEAR(where().x - from.x, 2.0, 0.05);
    EXPECT_NEAR(where().y - from.y, 1.5 - 0.5 * 9.81 * 0.25, 0.05);
}

TEST_F(LooseWorldTest, OnlyWhoIsNearAndFirstGetsIt) {
    put(LooseKind::Ball, 0.5, 0.11, 0.0);
    stand(kAda, 0.0);
    stand(kBen, 4.0);
    EXPECT_FALSE(world_.take(kBen, Hand::Left, kThing));
    stand(kBen, 1.0);
    EXPECT_TRUE(world_.take(kBen, Hand::Left, kThing));
    EXPECT_FALSE(world_.take(kAda, Hand::Left, kThing));
    world_.leave(kBen);
    EXPECT_TRUE(world_.take(kAda, Hand::Left, kThing));
}

TEST_F(LooseWorldTest, ALostConnectionLetsGo) {
    put(LooseKind::Ball, 0.5, 0.11, 0.0);
    stand(kAda, 0.0);
    ASSERT_TRUE(world_.take(kAda, Hand::Right, kThing));
    world_.wish(kAda, Hand::Right, to(0.5, 1.0, 0.0));
    wait(static_cast<int>(Hold::kPatienceTicks) - 1);
    EXPECT_NE(world_.hold_of(kThing), nullptr);
    wait(90);
    EXPECT_EQ(world_.hold_of(kThing), nullptr);
    EXPECT_LT(where().y, 0.5);
}

TEST_F(LooseWorldTest, NobodyReachesFurtherThanTheirArm) {
    put(LooseKind::Ball, 0.5, 0.11, 0.0);
    stand(kAda, 0.0);
    ASSERT_TRUE(world_.take(kAda, Hand::Right, kThing));
    for (int i = 0; i < 60; ++i) {
        stand(kAda, 0.0);
        world_.wish(kAda, Hand::Right, to(30.0, 0.85, 0.0));
        world_.tick();
    }
    EXPECT_LT(where().x, 1.6);
}

TEST_F(LooseWorldTest, AThingThatIsCaughtSlipsOutOfTheHand) {
    put(LooseKind::Ball, 0.5, 0.11, 0.0);
    stand(kAda, 0.0);
    ASSERT_TRUE(world_.take(kAda, Hand::Right, kThing));
    // Under a plate that nobody can lift.
    physics::BodyKind plate;
    plate.shape = physics::ShapeId{2};
    plate.material = physics::MaterialId{2};
    plate.motion = physics::Motion::Fixed;
    plate.scale = {5.0F, 0.5F, 5.0F};
    ASSERT_EQ(world_.put({.card = {physics::BodyId{9}, physics::KindId{}},
                          .made = plate,
                          .place = at(1.0, 0.5, 0.0)}),
              physics::Refusal::None);
    for (int i = 0; i < 60; ++i) {
        world_.wish(kAda, Hand::Right, to(0.5, 1.4, 0.0));
        world_.tick();
    }
    EXPECT_EQ(world_.hold_of(kThing), nullptr);
    EXPECT_LT(where().y, 0.4);
}

TEST_F(LooseWorldTest, WhoeverWalksIntoABallKicksIt) {
    put(LooseKind::Ball, 1.0, 0.11, 0.0);
    for (int i = 0; i < 45; ++i) {
        stand(kAda, 0.05 * i);
        world_.tick();
    }
    EXPECT_GT(where().x, 2.2);
}

TEST_F(LooseWorldTest, ABallThatSomebodyThrowsMeetsOthersButNotThemselves) {
    put(LooseKind::Ball, 0.3, 1.2, 0.0);
    stand(kAda, 0.0);
    stand(kBen, 2.0);
    ASSERT_TRUE(world_.take(kAda, Hand::Right, kThing));
    // Through their own body, towards the other.
    for (int i = 0; i < 12; ++i) {
        stand(kAda, 0.0);
        stand(kBen, 2.0);
        world_.wish(kAda, Hand::Right, to(-0.6 + 0.12 * i, 1.2, 0.0, 3.6));
        world_.tick();
    }
    world_.let_go(kAda, Hand::Right);
    auto furthest = 0.0;
    for (int i = 0; i < 30; ++i) {
        stand(kAda, 0.0);
        stand(kBen, 2.0);
        world_.tick();
        furthest = std::max(furthest, where().x);
    }
    EXPECT_GT(furthest, 1.5);
    EXPECT_LT(furthest, 2.0);
}

TEST_F(LooseWorldTest, WhatLiesStillCostsNothing) {
    put(LooseKind::Crate, 0.0, 0.21, 0.0);
    stand(kAda, 50.0);
    wait(60);
    EXPECT_TRUE(world_.is_still());
}

/// As when a device shows ahead what the server works out.
TEST_F(LooseWorldTest, TheSameNewsGivesTheSameToTheLastBit) {
    LooseWorld<LevelLand> other{LevelLand{}};
    for (std::uint32_t i = 0; i < 20; ++i) {
        const auto kind = i % 2 == 0 ? LooseKind::Ball : LooseKind::Crate;
        const physics::Thing thing{.card = {physics::BodyId{i + 1}, LooseCatalogue::number(kind)},
                                   .place = at(0.3 * (i % 5), 0.3 + 0.5 * i, 0.2 * (i % 3))};
        ASSERT_EQ(world_.put(thing), physics::Refusal::None);
        ASSERT_EQ(other.put(thing), physics::Refusal::None);
    }
    for (int tick = 0; tick < 300; ++tick) {
        for (auto* world : {&world_, &other}) {
            world->stand(kAda, at(0.4 * std::sin(0.1 * tick), 0.0, 0.5));
            if (tick == 100) {
                static_cast<void>(world->take(kAda, Hand::Left, physics::BodyId{3}));
            }
            world->wish(kAda, Hand::Left, to(0.5, 1.0 + 0.2 * std::sin(0.2 * tick), 0.3));
            world->tick();
        }
    }
    for (std::uint32_t i = 1; i <= 20; ++i) {
        EXPECT_EQ(world_.look_at(physics::BodyId{i})->place, other.look_at(physics::BodyId{i})->place);
        EXPECT_EQ(world_.look_at(physics::BodyId{i})->speed, other.look_at(physics::BodyId{i})->speed);
    }
}

TEST_F(LooseWorldTest, ABallFloatsWhereItFellIntoTheWater) {
    LooseWorld<LevelLand, Flood> sea{LevelLand{}, 1, Flood{}};
    ASSERT_EQ(sea.put({.card = {kThing, LooseCatalogue::number(LooseKind::Ball)},
                       .place = at(0.0, 8.0, 0.0)}),
              physics::Refusal::None);
    for (int i = 0; i < 900; ++i) {
        sea.tick();
    }
    EXPECT_NEAR(frame_.from(sea.look_at(kThing)->place).y, 3.0, 0.11);
    EXPECT_TRUE(sea.look_at(kThing)->is_asleep);
}

TEST_F(LooseWorldTest, NonInteractableThingCannotBeGrabbedUntilEnabled) {
    put(LooseKind::Ball, 0.4, 0.5, 0.0);
    stand(kAda, 0.0);
    world_.set_interactable(kThing, false);
    EXPECT_FALSE(world_.is_interactable(kThing));
    EXPECT_FALSE(world_.take(kAda, Hand::Right, kThing));
    world_.set_interactable(kThing, true);
    EXPECT_TRUE(world_.take(kAda, Hand::Right, kThing));
    world_.set_interactable(kThing, false);
    EXPECT_EQ(world_.hold_of(kThing), nullptr);
}

}  // namespace
}  // namespace vw::loose::test
