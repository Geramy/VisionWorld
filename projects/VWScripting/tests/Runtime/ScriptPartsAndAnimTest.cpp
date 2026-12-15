#include <VWScripting/Runtime/ScriptEngine.hpp>

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace vw::scripting {
namespace {

TEST(ScriptPartsAndAnimTest, PartClicksTargetNameAndIdAndDriveAnimations) {
    struct Played {
        std::string name;
        bool loop = false;
        double speed = 1.0;
    };
    std::vector<Played> played;
    std::vector<std::string> stopped;
    std::vector<std::pair<std::string, bool>> solids;
    std::vector<std::pair<std::string, ScriptVec3>> rots;

    ScriptHost host;
    host.play_animation = [&](ThingId, const std::string& name, bool loop, double speed) {
        played.push_back({name, loop, speed});
        return true;
    };
    host.stop_animation = [&](ThingId, const std::string& name) { stopped.push_back(name); };
    host.set_part_solid = [&](ThingId, std::uint32_t, const std::string& name, bool solid) {
        solids.push_back({name, solid});
        return true;
    };
    host.set_part_transform = [&](ThingId, std::uint32_t, const std::string& name, ScriptVec3,
                                  ScriptVec3 rot) {
        rots.push_back({name, rot});
        return true;
    };
    host.get_parts = [](ThingId) {
        return std::vector<ScriptPartInfo>{{1, "CabinDoor"}, {2, "CyclicStick"}};
    };
    host.get_animations = [](ThingId) {
        return std::vector<ScriptAnimInfo>{{"OpenDoor", 1.2}, {"SpinRotors", 1.0}};
    };

    ScriptEngine engine{host};
    constexpr ThingId kHeli{500};
    const auto err = engine.load(kHeli, PersonId{7}, R"(
        local doorOpen = false
        local parts = object:getParts()
        local anims = object:getAnimations()
        print("counts:" .. tostring(#parts) .. "," .. tostring(#anims))

        object:onPartClick("CabinDoor", function(_player, partName, partId)
            doorOpen = not doorOpen
            object:playAnimation(if doorOpen then "OpenDoor" else "CloseDoor", false, 1.0)
            object:setPartSolid("CabinDoor", not doorOpen)
            print("door:" .. partName .. ":" .. tostring(partId))
        end)

        object:onPartClick(2, function(_player, partName, partId)
            object:playAnimation("SpinRotors", true, 3.0)
            object:setPartTransform("CyclicStick", 0, 0, 0, -12, 0, 5)
            print("stick:" .. partName .. ":" .. tostring(partId))
        end)

        function onClick(_player, partName, partId)
            print("global:" .. partName .. ":" .. tostring(partId))
        end
    )");
    ASSERT_FALSE(err.has_value()) << err->message;

    engine.dispatch_click(kHeli, PlayerId{10}, 1, "CabinDoor");
    engine.dispatch_click(kHeli, PlayerId{10}, 2, "CyclicStick");

    const auto* inst = engine.find(kHeli);
    ASSERT_NE(inst, nullptr);
    EXPECT_TRUE(inst->errors().empty());
    ASSERT_GE(inst->console().size(), 5U);
    EXPECT_EQ(inst->console()[0], "counts:2,2");
    EXPECT_EQ(inst->console()[1], "door:CabinDoor:1");
    EXPECT_EQ(inst->console()[2], "global:CabinDoor:1");
    EXPECT_EQ(inst->console()[3], "stick:CyclicStick:2");
    EXPECT_EQ(inst->console()[4], "global:CyclicStick:2");

    ASSERT_EQ(played.size(), 2U);
    EXPECT_EQ(played[0].name, "OpenDoor");
    EXPECT_FALSE(played[0].loop);
    EXPECT_EQ(played[1].name, "SpinRotors");
    EXPECT_TRUE(played[1].loop);
    EXPECT_DOUBLE_EQ(played[1].speed, 3.0);

    ASSERT_EQ(solids.size(), 1U);
    EXPECT_EQ(solids[0].first, "CabinDoor");
    EXPECT_FALSE(solids[0].second);

    ASSERT_EQ(rots.size(), 1U);
    EXPECT_EQ(rots[0].first, "CyclicStick");
    EXPECT_DOUBLE_EQ(rots[0].second.x, -12.0);
    EXPECT_DOUBLE_EQ(rots[0].second.z, 5.0);
}

TEST(ScriptPartsAndAnimTest, MenusFirstFreeSeatAndHandControlsWorkInLuau) {
    std::vector<things::ThingMenuOption> menu;
    std::vector<things::ThingSeat> seats;
    std::vector<things::PartControl> controls;

    ScriptHost host;
    host.set_menu = [&](ThingId, std::vector<things::ThingMenuOption> items) {
        menu = std::move(items); return true;
    };
    host.add_seat = [&](ThingId, const things::ThingSeat& seat) {
        seats.push_back(seat); return true;
    };
    host.get_seats = [&](ThingId) { return seats; };
    host.sit_player = [&](ThingId, PlayerId p, const std::string& wanted) -> std::optional<std::string> {
        for (auto& s : seats) {
            if (s.occupant == p) return s.id;
        }
        for (auto& s : seats) {
            if (s.occupant == PlayerId{} && (wanted.empty() || s.id == wanted)) {
                s.occupant = p;
                return s.id;
            }
        }
        return std::nullopt;
    };
    host.stand_player = [&](ThingId, PlayerId p) {
        for (auto& s : seats) {
            if (s.occupant == p) { s.occupant = PlayerId{}; return true; }
        }
        return false;
    };
    host.add_control = [&](ThingId, const std::string& name, const things::PartControl& ctrl) {
        auto copy = ctrl;
        if (copy.part_id == 0U) copy.part_id = (name == "CyclicStick" ? 3U : 4U);
        controls.push_back(copy);
        return true;
    };

    ScriptEngine engine{host};
    constexpr ThingId kHeli{501};
    const auto err = engine.load(kHeli, PersonId{7}, R"(
        object:setMenu({
            { id = "sit", label = "Sit", symbol = "chair" },
            { id = "engine", label = "Start Engine", symbol = "fan.fill" },
        })
        object:addSeat("pilot", 0.79, -1.78, 3.65, 180)
        object:addSeat("copilot", -0.15, -1.78, 3.65, 180)
        object:addControl("CyclicStick", "joystick", { minX = -25, maxX = 25, minY = -25, maxY = 25, reach = 0.95 })
        object:onMenuAction(function(player, actionId)
            if actionId == "sit" then
                local seat = object:sit(player)
                print("sat:" .. (seat or "full"))
            end
        end)
        object:onControl("CyclicStick", function(_player, x, y, active)
            print(string.format("ctrl:%.2f,%.2f,%s", x, y, tostring(active)))
        end)
        function onSit(_player, seatId) print("onsit:" .. seatId) end
        function onStand(_player, seatId) print("onstand:" .. seatId) end
    )");
    ASSERT_FALSE(err.has_value()) << err->message;
    ASSERT_EQ(menu.size(), 2U);
    ASSERT_EQ(seats.size(), 2U);
    ASSERT_EQ(controls.size(), 1U);
    EXPECT_FLOAT_EQ(controls[0].reach, 0.95F);

    // Player 1 gets first free chair ("pilot"), Player 2 gets second ("copilot"), Player 3 gets "full".
    engine.dispatch_menu_action(kHeli, PlayerId{1}, "sit");
    engine.dispatch_menu_action(kHeli, PlayerId{2}, "sit");
    engine.dispatch_menu_action(kHeli, PlayerId{3}, "sit");
    engine.dispatch_sit(kHeli, PlayerId{1}, "pilot");
    engine.dispatch_stand(kHeli, PlayerId{1}, "pilot");
    engine.dispatch_control(kHeli, PlayerId{1}, 3, "CyclicStick", 0.5, -0.25, true);

    const auto* inst = engine.find(kHeli);
    ASSERT_NE(inst, nullptr);
    EXPECT_TRUE(inst->errors().empty());
    ASSERT_EQ(inst->console().size(), 6U);
    EXPECT_EQ(inst->console()[0], "sat:pilot");
    EXPECT_EQ(inst->console()[1], "sat:copilot");
    EXPECT_EQ(inst->console()[2], "sat:full");
    EXPECT_EQ(inst->console()[3], "onsit:pilot");
    EXPECT_EQ(inst->console()[4], "onstand:pilot");
    EXPECT_EQ(inst->console()[5], "ctrl:0.50,-0.25,true");
}

}  // namespace
}  // namespace vw::scripting
