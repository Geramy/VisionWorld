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

}  // namespace
}  // namespace vw::scripting
