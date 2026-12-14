#include <VWScripting/Runtime/ScriptEngine.hpp>

#include <VWLoose/Things/LooseCatalogue.hpp>
#include <VWLoose/World/LooseWorld.hpp>
#include <VWPhysics/Registry/IGround.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace vw::scripting {
namespace {

class FlatGround : public physics::IGround<FlatGround> {
public:
    static constexpr physics::PartId kId{50};
private:
    friend class physics::IGround<FlatGround>;
    [[nodiscard]] bool do_heights(const physics::GroundWindow&, std::span<float> heights) const {
        std::ranges::fill(heights, 0.0F);
        return true;
    }
};

TEST(ScriptPhysicsAndPlayerTest, PlayerControlsRequireAvatarOrHudWearAttachment) {
    int impulses = 0;
    int velocities = 0;
    int moves = 0;
    int gravities = 0;
    int huds = 0;
    PlayerId last_controlled{};
    ScriptVec3 last_impulse{};

    ScriptHost host;
    host.find_player = [](PlayerId id) -> std::optional<PlayerInfo> {
        if (id == PlayerId{1}) return PlayerInfo{id, "ada", "Ada", PersonId{1}, {1, 2, 3}};
        if (id == PlayerId{2}) return PlayerInfo{id, "grace", "Grace", PersonId{2}, {4, 2, 3}};
        return std::nullopt;
    };
    host.players_near = [](ThingId, double) {
        return std::vector<PlayerInfo>{
            {PlayerId{1}, "ada", "Ada", PersonId{1}, {1, 2, 3}},
            {PlayerId{2}, "grace", "Grace", PersonId{2}, {4, 2, 3}},
        };
    };
    host.player_apply_impulse = [&](PlayerId p, ScriptVec3 v) {
        ++impulses; last_controlled = p; last_impulse = v; return true;
    };
    host.player_set_velocity = [&](PlayerId, ScriptVec3) { ++velocities; return true; };
    host.player_move_to = [&](PlayerId, ScriptVec3) { ++moves; return true; };
    host.player_set_gravity_scale = [&](PlayerId, double) { ++gravities; return true; };
    host.show_hud = [&](PlayerId, const std::string&, const std::string&, const std::string&) {
        ++huds; return true;
    };

    ScriptEngine engine{host};
    ASSERT_FALSE(engine.load(ThingId{10}, PersonId{1}, R"(
        function onTouch(player)
            local ok1 = player:applyImpulse(0, 8, 0)
            local ok2 = player:setVelocity(1, 2, 3)
            local ok3 = player:moveTo(0, 5, 0)
            local ok4 = player:setGravityScale(0.25)
            local ok5 = player:showHud("top_right", "boost", "ON")
            print(tostring(ok1) .. "," .. tostring(ok2) .. "," .. tostring(ok3) .. "," .. tostring(ok4) .. "," .. tostring(ok5))
            -- Try to control every nearby player: ONLY the wearer should succeed!
            for _, other in ipairs(object:playersNear(20)) do
                if not other:isWearing() then
                    assert(other:applyImpulse(0, 99, 0) == false, "must not control non-wearer")
                    assert(other:name() ~= "", "reading other player info is allowed")
                end
            end
        end
    )").has_value());

    auto* inst = engine.find(ThingId{10});
    ASSERT_NE(inst, nullptr);

    // 1) Not worn by anyone -> ALL player controls denied!
    inst->on_touch(PlayerId{1});
    EXPECT_TRUE(inst->errors().empty());
    EXPECT_EQ(impulses, 0);
    EXPECT_EQ(velocities, 0);
    EXPECT_EQ(moves, 0);
    EXPECT_EQ(gravities, 0);
    EXPECT_EQ(huds, 0);
    EXPECT_EQ(inst->console().back(), "false,false,false,false,false");

    // 2) Worn on Ada's avatar -> Ada's controls succeed, Grace's remain blocked!
    engine.attach(ThingId{10}, PlayerId{1}, "upper_back", /*is_hud=*/false);
    inst->on_touch(PlayerId{1});
    EXPECT_TRUE(inst->errors().empty());
    EXPECT_EQ(impulses, 1);
    EXPECT_EQ(last_controlled, PlayerId{1});
    EXPECT_EQ(last_impulse, (ScriptVec3{0, 8, 0}));
    EXPECT_EQ(velocities, 1);
    EXPECT_EQ(moves, 1);
    EXPECT_EQ(gravities, 1);
    EXPECT_EQ(huds, 1);
    EXPECT_EQ(inst->console().back(), "true,true,true,true,true");

    // 3) Grace attaches the item to her HUD -> Grace's controls now succeed, Ada's are blocked!
    engine.attach(ThingId{10}, PlayerId{2}, "top_right", /*is_hud=*/true);
    inst->on_touch(PlayerId{1});
    EXPECT_EQ(impulses, 1) << "Ada no longer wears it";
    inst->on_touch(PlayerId{2});
    EXPECT_EQ(impulses, 2);
    EXPECT_EQ(last_controlled, PlayerId{2});

    // 4) Detached -> controls blocked again!
    engine.detach(ThingId{10}, PlayerId{2});
    inst->on_touch(PlayerId{2});
    EXPECT_EQ(impulses, 2);
}

TEST(ScriptPhysicsAndPlayerTest, LuauScriptControlsRealLooseWorldPhysicsBody) {
    loose::LooseWorld<FlatGround> world{FlatGround{}};
    const auto frame = globe::LocalFrame::facing_north(globe::Place::above({0.0, 0.0, 1.0}, 0.0));
    constexpr ThingId kThing{50};
    constexpr physics::BodyId kBody{50};
    things::Hold hold = things::Hold::Fixed;

    ScriptHost host;
    host.get_hold = [&](ThingId) { return hold; };
    host.set_hold = [&](ThingId, things::Hold next) {
        hold = next;
        world.remove(kBody);
        if (next == things::Hold::Loose) {
            return world.put({.card = {kBody, loose::LooseCatalogue::number(loose::LooseKind::Ball)},
                              .place = frame.at({0.0, 0.5, 0.0})}) == physics::Refusal::None;
        }
        return true;
    };
    host.apply_impulse = [&](ThingId, ScriptVec3 v) {
        if (hold != things::Hold::Loose) return false;
        const auto vec = frame.turn_to({v.x, v.y, v.z});
        world.push(kBody, {static_cast<float>(vec.x), static_cast<float>(vec.y), static_cast<float>(vec.z)});
        return true;
    };
    host.get_position = [&](ThingId) -> ScriptVec3 {
        if (const auto view = world.look_at(kBody)) {
            const auto local = frame.from(view->place);
            return {local.x, local.y, local.z};
        }
        return {};
    };

    ScriptEngine engine{host};
    ASSERT_FALSE(engine.load(kThing, PersonId{1}, R"(
        function onTouch(player)
            object:setPhysical(true)
            assert(object:isPhysical() == true)
            assert(object:isCollidable() == true)
            assert(object:applyImpulse(0, 6, 0) == true)
        end
        function onCollide(other, impact)
            print("hit:" .. tostring(other) .. ":" .. tostring(impact))
        end
    )").has_value());

    engine.find(kThing)->on_touch(PlayerId{1});
    EXPECT_TRUE(engine.find(kThing)->errors().empty());
    ASSERT_TRUE(world.look_at(kBody).has_value());
    const double start_y = frame.from(world.look_at(kBody)->place).y;
    for (int i = 0; i < 6; ++i) {
        world.tick();
    }
    const double peak_y = frame.from(world.look_at(kBody)->place).y;
    EXPECT_GT(peak_y, start_y + 1.0) << "Luau impulse should launch the real physics ball upward";

    engine.notify_collision(kThing, ThingId{99}, 4.5);
    ASSERT_EQ(engine.find(kThing)->console().size(), 1U);
    EXPECT_EQ(engine.find(kThing)->console()[0], "hit:99:4.5");
}

TEST(ScriptPhysicsAndPlayerTest, JointLimitsInteractableAndRotorcraftBindingsValidateInputs) {
    bool interactable = false;
    std::optional<physics::JointLimits> joint_limits;
    std::optional<physics::RotorMake> rotor_make;
    std::optional<physics::RotorControls> rotor_ctrl;
    ScriptJointReading reading{.a = 0.5, .b = -0.25, .unit_a = 0.75, .unit_b = 0.375};

    ScriptHost host;
    host.set_interactable = [&](ThingId, bool on) { interactable = on; return true; };
    host.is_interactable = [&](ThingId) { return interactable; };
    host.set_joint = [&](ThingId, const physics::JointLimits& l) {
        joint_limits = l;
        interactable = true;
        return true;
    };
    host.clear_joint = [&](ThingId) { joint_limits.reset(); };
    host.get_joint = [&](ThingId) { return reading; };
    host.set_rotorcraft = [&](ThingId, const physics::RotorMake& m) { rotor_make = m; return true; };
    host.set_rotor_controls = [&](ThingId, const physics::RotorControls& c) {
        rotor_ctrl = c;
        return true;
    };

    ScriptEngine engine{host};
    ASSERT_FALSE(engine.load(ThingId{77}, PersonId{1}, R"(
        assert(object:isInteractable() == false)
        assert(object:setInteractable(true) == true)
        assert(object:isInteractable() == true)
        assert(object:setGimbal(25, 20, 40, 12) == true)
        assert(object:setGimbal(-5, 20, 40, 12) == false)
        assert(object:setHinge(0, 45, -1, 10) == false)
        assert(object:setRotorcraft(18000, 3500, 3000, 2500) == true)
        assert(object:setRotorcraft(0/0, 1, 1, 1) == false)
        assert(object:setRotorControls(0.8, 0.5, -0.2, 0.1) == true)
        assert(object:jointA() == 0.5)
        assert(object:jointUnitA() == 0.75)
        function onJointChanged(a, b)
            print(string.format("%.2f,%.2f", a, b))
        end
    )").has_value());

    ASSERT_TRUE(joint_limits.has_value());
    EXPECT_EQ(joint_limits->kind, physics::JointKind::Gimbal);
    EXPECT_TRUE(joint_limits->circular_limit);
    ASSERT_TRUE(rotor_make.has_value());
    EXPECT_FLOAT_EQ(rotor_make->max_thrust, 18000.0F);
    ASSERT_TRUE(rotor_ctrl.has_value());
    EXPECT_FLOAT_EQ(rotor_ctrl->collective, 0.8F);

    engine.notify_joint_changed(ThingId{77}, 0.6, -0.4);
    auto* inst = engine.find(ThingId{77});
    ASSERT_NE(inst, nullptr);
    EXPECT_TRUE(inst->errors().empty());
    ASSERT_EQ(inst->console().size(), 1U);
    EXPECT_EQ(inst->console()[0], "0.60,-0.40");
}

}  // namespace
}  // namespace vw::scripting
