#include <VWScripting/Runtime/ScriptEngine.hpp>

#include <gtest/gtest.h>

namespace vw::scripting {
namespace {

TEST(ScriptSandboxTest, StripsUnsafeLibrariesAndFreezesGlobals) {
    ScriptHost host;
    ScriptEngine engine{host};
    const auto err = engine.load(ThingId{1}, PersonId{1}, R"(
        function onLoad(slept)
            assert(os == nil, "os must be stripped")
            assert(io == nil, "io must be stripped")
            assert(debug == nil, "debug must be stripped")
            assert(coroutine == nil, "coroutine must be stripped")
            assert(require == nil, "require must be stripped")
            assert(dofile == nil, "dofile must be stripped")
            assert(loadfile == nil, "loadfile must be stripped")
            assert(loadstring == nil, "loadstring must be stripped")
            assert(getfenv == nil, "getfenv must be stripped")
            assert(setfenv == nil, "setfenv must be stripped")
            print("sandbox ok")
        end
    )");
    ASSERT_FALSE(err.has_value());
    const auto* inst = engine.find(ThingId{1});
    ASSERT_NE(inst, nullptr);
    EXPECT_TRUE(inst->errors().empty());
    ASSERT_EQ(inst->console().size(), 1U);
    EXPECT_EQ(inst->console()[0], "sandbox ok");
}

TEST(ScriptSandboxTest, AbortsInfiniteLoopWithinCpuBudget) {
    ScriptHost host;
    ScriptLimits limits{.max_memory_bytes = 1024 * 1024, .max_interrupt_steps = 5'000};
    ScriptEngine engine{host, limits};
    const auto err = engine.load(ThingId{2}, PersonId{1}, R"(
        function onTouch(player)
            while true do end
        end
        function onSpawn()
            print("alive")
        end
    )", /*is_new_spawn=*/true);
    ASSERT_FALSE(err.has_value());
    auto* inst = engine.find(ThingId{2});
    ASSERT_NE(inst, nullptr);
    inst->on_touch(PlayerId{1});
    ASSERT_FALSE(inst->errors().empty());
    EXPECT_NE(inst->errors().back().message.find("CPU budget"), std::string::npos);
    // Subsequent events still run cleanly after an aborted event.
    inst->on_spawn();
    EXPECT_EQ(inst->console().size(), 2U);
}

TEST(ScriptSandboxTest, EnforcesMemoryLimitAgainstAllocationBomb) {
    ScriptHost host;
    ScriptLimits limits{.max_memory_bytes = 512 * 1024, .max_interrupt_steps = 50'000};
    ScriptEngine engine{host, limits};
    const auto err = engine.load(ThingId{3}, PersonId{1}, R"(
        function onTouch(player)
            local bomb = {}
            for i = 1, 10000 do
                bomb[i] = string.rep("A", 4096)
            end
        end
    )");
    ASSERT_FALSE(err.has_value());
    auto* inst = engine.find(ThingId{3});
    ASSERT_NE(inst, nullptr);
    inst->on_touch(PlayerId{1});
    EXPECT_FALSE(inst->errors().empty());
    EXPECT_LE(inst->memory_used(), limits.max_memory_bytes);
}

TEST(ScriptSandboxTest, PreventsTamperingWithFrozenStandardLibraries) {
    ScriptHost host;
    ScriptEngine engine{host};
    const auto err = engine.load(ThingId{4}, PersonId{1}, R"(
        function onTouch(player)
            math.sin = function() return 0 end
        end
    )");
    ASSERT_FALSE(err.has_value());
    auto* inst = engine.find(ThingId{4});
    ASSERT_NE(inst, nullptr);
    inst->on_touch(PlayerId{1});
    EXPECT_FALSE(inst->errors().empty());
}

TEST(ScriptSandboxTest, RejectsNaNInfinityAndOutOfRangeBindingArguments) {
    int calls = 0;
    ScriptHost host;
    host.turn_to = [&](ThingId, double, double) { ++calls; };
    host.spin = [&](ThingId, double) { ++calls; };
    host.set_color = [&](ThingId, double, double, double) { ++calls; };
    host.set_near = [&](ThingId, double) { ++calls; };
    host.player_set_gravity_scale = [&](PlayerId, double) { ++calls; return true; };

    ScriptEngine engine{host};
    ASSERT_FALSE(engine.load(ThingId{5}, PersonId{1}, R"(
        function onTouch(player)
            local nan = 0 / 0
            local inf = math.huge
            assert(load == nil, "load must be stripped")
            object:turnTo(nan, 1)
            object:turnTo(90, -1)
            object:spin(inf)
            object:setColor(nan, 0.5, 0.5)
            object:setNear(-3)
            assert(player:setGravityScale(-1) == false)
            assert(player:setGravityScale(nan) == false)
            assert(player:setGravityScale(5) == false)
        end
    )").has_value());
    engine.attach(ThingId{5}, PlayerId{1}, "upper_back", false);
    engine.find(ThingId{5})->on_touch(PlayerId{1});
    EXPECT_TRUE(engine.find(ThingId{5})->errors().empty());
    EXPECT_EQ(calls, 0);
}

}  // namespace
}  // namespace vw::scripting
