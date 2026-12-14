#include "../World/TestWorld.hpp"

#include <VWPhysics/Core/Moving.hpp>
#include <VWPhysics/Flight/Rotorcraft.hpp>
#include <VWPhysics/Registry/IGravity.hpp>
#include <VWPhysics/World/PhysicsWorld.hpp>

#include <gtest/gtest.h>

#include <cmath>

namespace vw::physics {
namespace {

struct FlatGravity : IGravity<FlatGravity> {
    static constexpr PartId kId{10};

    void do_pull_all(std::span<const globe::Vector> places, std::span<globe::Vector> pulls) const {
        for (std::size_t i = 0; i < places.size(); ++i) {
            pulls[i] = {0.0, -9.81, 0.0};
        }
    }
};

struct RotorForce : IForce<RotorForce> {
    static constexpr PartId kId{11};

    BodyId heli{1};
    RotorMake make = RotorMake::light_helicopter();
    RotorControls controls{};

    void do_push_all(std::span<const BodyView> views, std::span<Push> pushes) const {
        for (std::size_t i = 0; i < views.size(); ++i) {
            if (views[i].card.body == heli) {
                pushes[i] = Rotorcraft(views[i], make, controls, {0.0F, 1.0F, 0.0F}).push();
            }
        }
    }
};

Catalogue helicopter_catalogue() {
    Catalogue cat;
    static_cast<void>(cat.add(MaterialId{1}, {.friction = 0.6F, .bounce = 0.0F, .density = 1000.0F}));
    static_cast<void>(cat.add(ShapeId{1}, Shape::box({1.2F, 0.8F, 2.5F})));
    BodyKind kind;
    kind.shape = ShapeId{1};
    kind.material = MaterialId{1};
    kind.motion = Motion::Free;
    kind.kilograms = 1000.0F;
    static_cast<void>(cat.add(KindId{1}, kind));
    return cat;
}

TEST(RotorcraftTest, CollectiveLiftsOffAndCyclicFliesForwardAndYawTurns) {
    PhysicsWorld world{helicopter_catalogue(), Settings{}, Crew{ProcessorBackEnd{1}},
                       FlatGravity{}, test::Waves{0.0}, RotorForce{}};
    const globe::Place start = globe::Place::above({0.0, 1.0, 0.0}, 100.0);
    ASSERT_EQ(world.put({.card = {BodyId{1}, KindId{1}}, .place = start, .turn = Turn{}}),
              Refusal::None);

    // 1. Pull collective to 0.8 -> helicopter climbs smoothly against gravity.
    world.part<RotorForce>().controls = {.collective = 0.8F};
    for (int i = 0; i < 60; ++i) {
        world.step();
    }
    const auto climbed = world.look_at(BodyId{1});
    ASSERT_TRUE(climbed.has_value());
    EXPECT_GT((climbed->place - start).y, 4.0);
    EXPECT_GT(climbed->speed.y, 1.0F);

    // 2. Push cyclic forward (+pitch) -> helicopter pitches nose down and accelerates along -Z.
    world.part<RotorForce>().controls = {.collective = 0.65F, .pitch = 0.7F};
    for (int i = 0; i < 60; ++i) {
        world.step();
    }
    const auto forward = world.look_at(BodyId{1});
    ASSERT_TRUE(forward.has_value());
    EXPECT_LT(forward->speed.z, -2.0F);
    EXPECT_LT((forward->place - climbed->place).z, -1.0);

    // 3. Apply right yaw -> nose turns toward +X.
    world.part<RotorForce>().controls = {.collective = 0.60F, .yaw = 0.8F};
    for (int i = 0; i < 45; ++i) {
        world.step();
    }
    const auto turned = world.look_at(BodyId{1});
    ASSERT_TRUE(turned.has_value());
    const Real3 nose = turned->turn.apply({0.0F, 0.0F, -1.0F});
    EXPECT_GT(nose.x, 0.2F);
}

TEST(RotorcraftTest, WorldStateTwistSpinsDynamicBody) {
    PhysicsWorld world{helicopter_catalogue(), Settings{}, Crew{ProcessorBackEnd{1}},
                       FlatGravity{}};
    const globe::Place start = globe::Place::above({0.0, 1.0, 0.0}, 100.0);
    ASSERT_EQ(world.put({.card = {BodyId{1}, KindId{1}}, .place = start, .turn = Turn{}}),
              Refusal::None);

    world.twist(BodyId{1}, {0.0F, 500.0F, 0.0F});
    world.step();
    const auto view = world.look_at(BodyId{1});
    ASSERT_TRUE(view.has_value());
    EXPECT_GT(view->spin.y, 0.1F);
}

}  // namespace
}  // namespace vw::physics
