#include <VWScripting/Runtime/ScriptEngine.hpp>

#include <gtest/gtest.h>

#include <map>
#include <string>

namespace vw::scripting {
namespace {

TEST(ScriptEngineTest, RunsEventsWaitTimersLoopAndOwnerScopedMessages) {
    std::map<ThingId, std::string> texts;
    std::map<std::pair<ThingId, std::string>, ScriptValue> saved;
    bool door_open = false;

    ScriptHost host;
    host.set_text = [&](ThingId id, const std::string& t) { texts[id] = t; };
    host.set_open = [&](ThingId, bool open) { door_open = open; };
    host.save_value = [&](ThingId id, const std::string& k, const ScriptValue& v) { saved[{id, k}] = v; };
    host.load_value = [&](ThingId id, const std::string& k) -> std::optional<ScriptValue> {
        const auto it = saved.find({id, k});
        return it != saved.end() ? std::optional{it->second} : std::nullopt;
    };
    host.find_player = [](PlayerId id) -> std::optional<PlayerInfo> {
        if (id == PlayerId{1}) return PlayerInfo{id, "ada-id", "Ada", PersonId{10}, {}};
        if (id == PlayerId{2}) return PlayerInfo{id, "bob-id", "Bob", PersonId{20}, {}};
        return std::nullopt;
    };

    ScriptEngine engine{host};
    // Object 1: waits 2s after touch, updates text, sends owner-scoped message.
    ASSERT_FALSE(engine.load(ThingId{1}, PersonId{10}, R"(
        local visits = 0
        function onLoad(slept)
            visits = object:saved("visits", 0)
        end
        function onTouch(player)
            visits += 1
            object:save("visits", visits)
            object:setText(player:name() .. " #" .. visits)
            send("ping", visits)
            wait(2)
            object:setText("ready")
        end
        function canUse(player)
            return player:isOwner()
        end
    )", true).has_value());

    // Object 2 (same owner): receives message and uses after()+cancel().
    ASSERT_FALSE(engine.load(ThingId{2}, PersonId{10}, R"(
        local t = nil
        function onMessage(name, value)
            if name == "ping" then
                object:open()
                if t then t:cancel() end
                t = after(1.5, function() object:close() end)
            end
        end
    )").has_value());

    // Object 3 (different owner): must NOT receive PersonId{10}'s message.
    ASSERT_FALSE(engine.load(ThingId{3}, PersonId{99}, R"(
        function onMessage(name, value)
            object:setText("leaked:" .. name)
        end
    )").has_value());

    EXPECT_TRUE(engine.find(ThingId{1})->can_use(PlayerId{1}));
    EXPECT_FALSE(engine.find(ThingId{1})->can_use(PlayerId{2}));

    engine.find(ThingId{1})->on_touch(PlayerId{1});
    EXPECT_EQ(texts[ThingId{1}], "Ada #1");
    engine.step(0.5);
    EXPECT_TRUE(door_open);
    EXPECT_FALSE(texts.contains(ThingId{3})) << "other owner's object must not hear send()";

    // After 1.5s more (total 2.0s), timer closes door and wait(2) finishes.
    engine.step(1.5);
    EXPECT_FALSE(door_open);
    EXPECT_EQ(texts[ThingId{1}], "ready");
    EXPECT_EQ(std::get<double>(saved[{ThingId{1}, "visits"}]), 1.0);
}

TEST(ScriptEngineTest, SharesCompiledBytecodeAcrossManyObjects) {
    ScriptHost host;
    ScriptEngine engine{host};
    const char* src = "local n = 0\nfunction loop(dt) n += dt end";
    for (std::uint64_t i = 1; i <= 5; ++i) {
        ASSERT_FALSE(engine.load(ThingId{i}, PersonId{1}, src).has_value());
    }
    EXPECT_EQ(engine.script_count(), 5U);
    EXPECT_EQ(engine.cached_bytecode_count(), 1U);
    engine.step(0.1);
    EXPECT_TRUE(engine.find(ThingId{1})->errors().empty());
}

}  // namespace
}  // namespace vw::scripting
