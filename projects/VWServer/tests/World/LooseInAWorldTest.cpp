#include "TwoInAWorld.hpp"

#include <VWLoose/News/LooseWire.hpp>
#include <VWLoose/Things/LooseCatalogue.hpp>
#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Packets/Land/VWLandRequestPacket.hpp>
#include <VWShared/Packets/Objects/VWLooseGripPacket.hpp>
#include <VWShared/Packets/Objects/VWThingRequestPacket.hpp>
#include <VWShared/Things/CityFrame.hpp>

#include <gtest/gtest.h>

#include <cstdint>

namespace vw::server {
namespace {

using namespace std::chrono_literals;

/// One takes a loose ball, another hears where it is, and both see it fall and come to rest.
class LooseInAWorldTest : public TwoInAWorld {
protected:
    static constexpr std::uint32_t kBall = 5;

    void put_ball() {
        // Where Ada stands, a little to the side of her, so the ball is within her reach.
        const auto where = place_of(ada_.avatars.at(ada_.player).position());
        EXPECT_EQ(world_.loose().desk().world().put(
                      {.card = {.body = physics::BodyId{kBall},
                                .kind = loose::LooseCatalogue::number(loose::LooseKind::Ball)},
                       .place = where.moved({0.5, 0.0, 0.0}, 0.0)}),
                  physics::Refusal::None);
    }

    [[nodiscard]] wire::LooseHand hand_at(const globe::Place& where, std::uint32_t count) const {
        const auto hold = loose::Hold{
            .hand = loose::Hand::Right,
            .thing = physics::BodyId{kBall},
            .wish = {.place = where, .turn = {}, .speed = {}, .spin = {}}};
        return loose::LooseWire::write(hold, count);
    }

    [[nodiscard]] physics::BodyView ball() {
        return *world_.loose().desk().world().look_at(physics::BodyId{kBall});
    }
};

TEST_F(LooseInAWorldTest, APlayerTakesALooseThingAndTheOtherHearsWhereItIs) {
    join_both();
    work_out_land(rules_.spawn);
    step();
    put_ball();
    for (auto i = 0; i < 5; ++i) {
        step();
    }
    // Ada takes it: the server says who has it, and both headsets hear where the ball is.
    ada_.send(packets::VWLooseGripPacket{hand_at(ball().place, 1), true});
    step();
    EXPECT_TRUE(world_.loose().desk().world().hold_of(physics::BodyId{kBall}) != nullptr)
        << "the server should have Ada holding the ball";
    EXPECT_EQ(ada_.loose_holders.at(kBall), static_cast<std::uint64_t>(ada_.player));
    EXPECT_EQ(grace_.loose_holders.at(kBall), static_cast<std::uint64_t>(ada_.player));
    ASSERT_TRUE(ada_.loose_things.contains(kBall));
    ASSERT_TRUE(grace_.loose_things.contains(kBall));

    // She lets go and it falls. Both hear it come to rest where it lands.
    ada_.send(packets::VWLooseGripPacket{hand_at(ball().place, 2), false});
    for (auto i = 0; i < 90; ++i) {
        step();
    }
    const auto rested = ball();
    for (const auto* headset : {&ada_, &grace_}) {
        ASSERT_TRUE(headset->loose_things.contains(kBall));
        const auto& heard = headset->loose_things.at(kBall).place;
        constexpr double kToleranceSteps = 65536.0 * 0.01;
        EXPECT_NEAR(static_cast<double>(heard.x), static_cast<double>(rested.place.x), kToleranceSteps);
        EXPECT_NEAR(static_cast<double>(heard.y), static_cast<double>(rested.place.y), kToleranceSteps);
        EXPECT_NEAR(static_cast<double>(heard.z), static_cast<double>(rested.place.z), kToleranceSteps);
    }
}

TEST_F(LooseInAWorldTest, PlacedThingMadePhysicalEntersLooseWorldAndReturnsWhenMadeSolidOrPhantom) {
    join_both();
    work_out_land(rules_.spawn);
    step();

    // Claim a nearby city (away from spawn) via Ada's land book directly.
    const auto city = land::CityPlace::facing_north(moved_by(rules_.spawn, {0.0F, 0.0F, 0.0F}));
    const things::CityFrame frame{city};
    const auto local = frame.local(rules_.spawn);
    const things::ThingForm box{.shape = things::Shape::Box,
                                .material = things::Material::Wood,
                                .size = things::ThingSize::cube(500)};
    const things::ThingPose pose{.place = things::ThingPlace::at({local.x + 2.0F, local.y + 1.5F, local.z})};

    // Simulate a settled LandChanges placing a physical box, then changing it to Phantom and Fixed.
    land::PlacedThing placed{
        .thing = {.id = ThingId{77}, .form = box, .pose = pose, .hold = things::Hold::Loose, .owner = PersonId{1}},
        .city = AreaId{1},
        .place = city};
    land::LandChanges to_loose;
    to_loose.things.put.push_back(placed);
    world_.loose().sync_things({to_loose}, world_.ownership().books());

    for (auto i = 0; i < 10; ++i) {
        step();
    }
    const auto body_id = physics::BodyId{77};
    ASSERT_TRUE(world_.loose().desk().world().look_at(body_id).has_value());
    EXPECT_TRUE(ada_.loose_things.contains(77));
    EXPECT_TRUE(grace_.loose_things.contains(77));

    // Switch to Phantom -> removed from loose physics.
    placed.thing.hold = things::Hold::Phantom;
    land::LandChanges to_phantom;
    to_phantom.things.put.push_back(placed);
    world_.loose().sync_things({to_phantom}, world_.ownership().books());
    EXPECT_FALSE(world_.loose().desk().world().look_at(body_id).has_value());

    // Switch back to Fixed -> stays out of loose physics.
    placed.thing.hold = things::Hold::Fixed;
    land::LandChanges to_fixed;
    to_fixed.things.put.push_back(placed);
    world_.loose().sync_things({to_fixed}, world_.ownership().books());
    EXPECT_FALSE(world_.loose().desk().world().look_at(body_id).has_value());
}

}  // namespace
}  // namespace vw::server
