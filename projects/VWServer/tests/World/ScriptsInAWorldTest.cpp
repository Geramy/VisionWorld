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

}  // namespace
}  // namespace vw::server
