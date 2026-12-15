#include "TwoInAWorld.hpp"

#include <gtest/gtest.h>

namespace vw::server {
namespace {

class ScriptsInAWorldTest : public TwoInAWorld {};

TEST_F(ScriptsInAWorldTest, LuauScriptDrivesServerPhysicsAndOnlyControlsWearingPlayer) {
    join_both();
    work_out_land(rules_.spawn);
    step();

    constexpr ThingId kScriptedBall{88};
    const auto err = world_.scripts().load(kScriptedBall, PersonId{1}, R"(
        function onTouch(player)
            -- Make the object physical and launch it upward so both players see it move.
            object:setPhysical(true)
            object:applyImpulse(0, 7, 0)
            -- Attempt to boost whoever touched it: succeeds ONLY if they wear this item!
            local ok1 = player:applyImpulse(0, 9, 0)
            local ok2 = player:setGravityScale(0.3)
            print(tostring(ok1) .. "," .. tostring(ok2))
            -- Attempting to control any other nearby player who isn't wearing it is always denied.
            for _, other in ipairs(object:playersNear(50)) do
                if not other:isWearing() then
                    assert(other:applyImpulse(0, 20, 0) == false, "non-wearer must not be controlled")
                end
            end
        end
    )", true);
    ASSERT_FALSE(err.has_value()) << err->message;

    auto* inst = world_.scripts().engine().find(kScriptedBall);
    ASSERT_NE(inst, nullptr);

    // 1) Grace touches it without wearing it: ball launches, both players hear it, Grace is NOT controlled.
    inst->on_touch(grace_.player);
    for (int i = 0; i < 6; ++i) {
        step();
    }
    EXPECT_TRUE(inst->errors().empty());
    EXPECT_TRUE(world_.loose().desk().world().look_at(physics::BodyId{88}).has_value());
    EXPECT_TRUE(ada_.loose_things.contains(88));
    EXPECT_TRUE(grace_.loose_things.contains(88));
    EXPECT_EQ(inst->console().back(), "false,false");
    EXPECT_FALSE(world_.scripts().take_player_effect(grace_.player).has_value());

    // 2) Ada wears the item on her HUD -> script can control Ada, still cannot control Grace!
    world_.scripts().attach(kScriptedBall, ada_.player, "top_right", /*is_hud=*/true);
    inst->on_touch(ada_.player);
    EXPECT_TRUE(inst->errors().empty());
    EXPECT_EQ(inst->console().back(), "true,true");
    const auto ada_effect = world_.scripts().take_player_effect(ada_.player);
    ASSERT_TRUE(ada_effect.has_value());
    EXPECT_DOUBLE_EQ(ada_effect->pending_impulse.y, 9.0);
    EXPECT_DOUBLE_EQ(ada_effect->gravity_scale, 0.3);
    EXPECT_FALSE(world_.scripts().take_player_effect(grace_.player).has_value());
}

TEST_F(ScriptsInAWorldTest, LuauHandControlsFlyPhysicalHelicopterWithinJointLimits) {
    join_both();
    work_out_land(rules_.spawn);
    step();

    constexpr ThingId kHeli{200};
    constexpr ThingId kCollective{201};
    constexpr ThingId kCyclic{202};
    constexpr PersonId kPilot{1};

    // Place a physical helicopter body (box hull, 1000 kg-scale via placed shape or dynamic box)
    // right above spawn, plus its cockpit collective & cyclic handles.
    const auto base_place = place_of(rules_.spawn).moved({2.0, 0.0, 0.0}, 12.0);
    const auto up = physics::Real3::from(base_place.up());
    const auto level_turn = physics::Turn::upright(up);
    auto& loose_world = world_.loose().desk().world();

    things::ThingForm heli_form;
    heli_form.shape = things::Shape::Box;
    heli_form.size = {2400, 1400, 4000};
    heli_form.material = things::Material::Metal;
    ASSERT_EQ(loose_world.put_placed(
                  {.body = physics::BodyId{200},
                   .kind = loose::LooseCatalogue::number(loose::LooseKind::Placed),
                   .tag = 200},
                  heli_form, base_place, level_turn),
              physics::Refusal::None);
    ASSERT_EQ(loose_world.put(
                  {.card = {physics::BodyId{201},
                            loose::LooseCatalogue::number(loose::LooseKind::Ball)},
                   .place = physics::moved_on(base_place, level_turn.apply({-3.0F, 0.0F, 0.0F})),
                   .turn = level_turn}),
              physics::Refusal::None);
    ASSERT_EQ(loose_world.put(
                  {.card = {physics::BodyId{202},
                            loose::LooseCatalogue::number(loose::LooseKind::Ball)},
                   .place = physics::moved_on(base_place, level_turn.apply({3.0F, 0.0F, 0.0F})),
                   .turn = level_turn}),
              physics::Refusal::None);

    const float heli_mass = loose_world.look_at(physics::BodyId{200})->kilograms;
    const std::string heli_script =
        "object:setRotorcraft(" + std::to_string(heli_mass * 22.0F) + ", " +
        std::to_string(heli_mass * 4.5F) + ", " + std::to_string(heli_mass * 3.5F) + ", " +
        std::to_string(heli_mass * 2.5F) + R"()
        local collective, pitch, roll, yaw = 0, 0, 0, 0
        function onMessage(name, value)
            if name == "collective" then collective = value
            elseif name == "cyclic_pitch" then pitch = value
            elseif name == "cyclic_roll" then roll = value
            elseif name == "yaw" then yaw = value end
            object:setRotorControls(collective, pitch, roll, yaw)
        end
    )";
    ASSERT_FALSE(world_.scripts().load(kHeli, kPilot, heli_script, true).has_value());

    // Collective lever: Hinge 0..45 degrees, spring=0 (friction hold).
    ASSERT_FALSE(world_.scripts().load(kCollective, kPilot, R"(
        assert(object:setHinge(0, 45, 0, 10) == true)
        assert(object:isInteractable() == true)
        function onJointChanged(a, b)
            send("collective", object:jointUnitA())
        end
    )", true).has_value());

    // Cyclic stick: Gimbal ±25 degrees circular stop, spring=40 (returns to center when let go).
    ASSERT_FALSE(world_.scripts().load(kCyclic, kPilot, R"(
        assert(object:setGimbal(25, 25, 40, 12) == true)
        assert(object:isInteractable() == true)
        function onJointChanged(pitch, roll)
            send("cyclic_pitch", pitch)
            send("cyclic_roll", roll)
        end
    )", true).has_value());

    world_.scripts().physics().attach_joint_to_parent(loose_world, kCollective, kHeli);
    world_.scripts().physics().attach_joint_to_parent(loose_world, kCyclic, kHeli);

    const double start_height = base_place.height();

    // 1) Pilot pulls collective lever forward past its 45 deg physical stop -> helicopter climbs!
    for (int i = 0; i < 45; ++i) {
        const auto h = loose_world.look_at(physics::BodyId{200});
        ASSERT_TRUE(h.has_value());
        const auto hand = physics::moved_on(h->place, h->turn.apply({0.0F, 0.05F, -0.5F}));
        ASSERT_TRUE(world_.scripts().physics().move_joint_hand(
            loose_world, world_.scripts().engine(), kCollective, hand, 1.0 / 30.0));
        step();
    }
    const auto climbed = loose_world.look_at(physics::BodyId{200});
    ASSERT_TRUE(climbed.has_value());
    EXPECT_GT(climbed->place.height(), start_height + 2.0)
        << "Pulling the collective Hinge lever via Luau must lift the physical helicopter";

    // 2) Pilot releases collective (it holds!) and pushes cyclic stick forward -> helicopter flies ahead!
    const auto before_forward = climbed->place;
    const auto ahead_dir = climbed->turn.apply({0.0F, 0.0F, -1.0F});
    for (int i = 0; i < 45; ++i) {
        const auto h = loose_world.look_at(physics::BodyId{200});
        ASSERT_TRUE(h.has_value());
        const auto hand = physics::moved_on(h->place, h->turn.apply({0.0F, 0.1F, -0.6F}));
        ASSERT_TRUE(world_.scripts().physics().move_joint_hand(
            loose_world, world_.scripts().engine(), kCyclic, hand, 1.0 / 30.0));
        step();
    }
    const auto flown = loose_world.look_at(physics::BodyId{200});
    ASSERT_TRUE(flown.has_value());
    const auto travel = physics::Real3::from(flown->place - before_forward);
    EXPECT_GT(travel.dot(ahead_dir), 1.5F)
        << "Pushing the cyclic Gimbal stick forward via Luau must fly the helicopter forward";

    // 3) Release cyclic: it springs back to neutral while no scripts hit errors!
    for (int i = 0; i < 40; ++i) {
        step();
    }
    EXPECT_TRUE(world_.scripts().engine().find(kHeli)->errors().empty());
    EXPECT_TRUE(world_.scripts().engine().find(kCollective)->errors().empty());
    EXPECT_TRUE(world_.scripts().engine().find(kCyclic)->errors().empty());
}

TEST_F(ScriptsInAWorldTest, FullScaleHelicopterMenuSitAndHandControlLiftsOff) {
    join_both();
    work_out_land(rules_.spawn);
    step();

    constexpr ThingId kHeli{300};
    // 1. Register helicopter script BEFORE the body enters LooseWorld (simulates Hold::Fixed on load).
    const auto err = world_.scripts().load(kHeli, PersonId{1}, R"(
        assert(object:setRotorcraft(44000, 18000, 14000, 12000) == true)
        object:addSeat("pilot", 0.79, -1.78, 3.65, 180)
        object:addSeat("copilot", -0.15, -1.78, 3.65, 180)
        object:addControl("CyclicStick", "joystick", { minX = -25, maxX = 25, minY = -25, maxY = 25, reach = 0.95 })
        object:addControl("CollectiveLever", "lever", { minX = 0, maxX = -40, reach = 0.85 })
        object:setMenu({ { id = "sit", label = "Sit", symbol = "chair" } })
        object:onMenuAction(function(player, actionId)
            if actionId == "sit" then object:sit(player) end
        end)
        object:onControl("CollectiveLever", function(_p, x, _y, _active)
            object:setRotorControls(x, 0.0, 0.0, 0.0)
        end)
    )", true);
    ASSERT_FALSE(err.has_value()) << err->message;

    // 2. Now make it a full-scale 14.75 x 5.66 x 18.89 m physical helicopter (2000 kg clamped).
    const auto base_place = place_of(rules_.spawn).moved({4.0, 0.0, 0.0}, 12.0);
    const auto level_turn = physics::Turn::upright(physics::Real3::from(base_place.up()));
    things::ThingForm heli_form;
    heli_form.shape = things::Shape::Box;
    heli_form.size = {14'752, 5'664, 18'891};
    heli_form.material = things::Material::Metal;
    auto& loose_world = world_.loose().desk().world();
    ASSERT_EQ(loose_world.put_placed({.body = physics::BodyId{300},
                                      .kind = loose::LooseCatalogue::number(loose::LooseKind::Placed),
                                      .tag = 300},
                                     heli_form, base_place, level_turn),
              physics::Refusal::None);
    EXPECT_FLOAT_EQ(loose_world.look_at(physics::BodyId{300})->kilograms, 2000.0F);

    // 3. Two players select "Sit" from quick-tap menu -> first free chairs ("pilot", "copilot").
    world_.scripts().engine().dispatch_menu_action(kHeli, ada_.player, "sit");
    world_.scripts().engine().dispatch_menu_action(kHeli, grace_.player, "sit");
    EXPECT_TRUE(world_.scripts().anims().is_seated(ada_.player));
    EXPECT_TRUE(world_.scripts().anims().is_seated(grace_.player));

    // 4. Pilot pulls CollectiveLever to 0.72 -> full-scale 2000 kg helicopter climbs cleanly!
    const double start_h = base_place.height();
    world_.scripts().engine().dispatch_control(kHeli, ada_.player, 2, "CollectiveLever", 0.72, 0.0, true);
    for (int i = 0; i < 60; ++i) { step(); }
    const auto lifted = loose_world.look_at(physics::BodyId{300});
    ASSERT_TRUE(lifted.has_value());
    EXPECT_GT(lifted->place.height(), start_h + 3.0)
        << "Full-scale 2000 kg helicopter must lift off cleanly when collective > 0.5";
    EXPECT_TRUE(world_.scripts().engine().find(kHeli)->errors().empty());
}

}  // namespace
}  // namespace vw::server
