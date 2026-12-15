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

}  // namespace
}  // namespace vw::scripting
