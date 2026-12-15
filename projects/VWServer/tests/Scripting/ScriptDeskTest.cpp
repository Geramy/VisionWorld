#include <VWServer/Scripting/ScriptDesk.hpp>

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <thread>

namespace vw::server {
namespace {

ScriptDesk::AccessCheckFn allow_owner(PersonId owner) {
    return [owner](PersonId caller, ThingId id) -> ScriptDesk::ObjectAccess {
        return {.can_edit = caller == owner,
                .object_json = "{\"id\":" + std::to_string(static_cast<std::uint64_t>(id)) +
                               ",\"hold\":\"Loose\"}"};
    };
}

std::vector<ScriptDesk::Outgoing> wait_for_ai(ScriptDesk& desk) {
    for (int i = 0; i < 200; ++i) {
        auto ready = desk.poll_ai();
        if (!ready.empty()) { return ready; }
        std::this_thread::sleep_for(std::chrono::milliseconds{5});
    }
    return {};
}

TEST(ScriptDeskTest, RefusesUnauthorizedPlayerAndAllowsOwnerSaveRunStopUndo) {
    scripting::ScriptEngine engine{{}};
    ScriptDesk desk(engine, ScriptAiConfig{}, [](const ScriptAiConfig&, std::string_view) {
        return ScriptAiHttpResult{200, "{}", ""};
    });
    const auto access = allow_owner(PersonId{10});

    // Stranger is refused.
    things::ScriptRequest load_req{.thing = ThingId{5}, .action = things::ScriptAction::Load};
    const auto denied = desk.handle(PeerId{2}, PersonId{99}, 1, load_req, access);
    EXPECT_FALSE(denied.state.can_edit);

    // Owner saves and runs a script that prints to console.
    things::ScriptRequest save_req{
        .thing = ThingId{5},
        .action = things::ScriptAction::SaveAndRun,
        .source = "print('helicopter ready')\nfunction loop(dt) end\n",
    };
    const auto saved = desk.handle(PeerId{1}, PersonId{10}, 2, save_req, access);
    EXPECT_TRUE(saved.state.can_edit);
    EXPECT_TRUE(saved.state.is_running);
    ASSERT_FALSE(saved.state.console.empty());
    EXPECT_EQ(saved.state.console.front(), "helicopter ready");

    // Broken script is rejected with line diagnostic while keeping previous script running.
    things::ScriptRequest bad_req{
        .thing = ThingId{5},
        .action = things::ScriptAction::SaveAndRun,
        .source = "function broken(\n",
    };
    const auto rejected = desk.handle(PeerId{1}, PersonId{10}, 3, bad_req, access);
    ASSERT_FALSE(rejected.state.diagnostics.empty());
    EXPECT_TRUE(rejected.state.diagnostics[0].is_error);
    EXPECT_TRUE(rejected.state.is_running);

    // Stop unloads the live script.
    const auto stopped = desk.handle(
        PeerId{1}, PersonId{10}, 4,
        things::ScriptRequest{.thing = ThingId{5}, .action = things::ScriptAction::Stop}, access);
    EXPECT_FALSE(stopped.state.is_running);
}

TEST(ScriptDeskTest, AiAgentUsesWorkspaceToolCallsAndNeverAutoPublishes) {
    scripting::ScriptEngine engine{{}};
    std::atomic<int> calls{0};
    std::string first_request_body;
    ScriptDesk desk(engine, ScriptAiConfig{.max_tool_rounds = 4},
                    [&](const ScriptAiConfig&, std::string_view req_json) -> ScriptAiHttpResult {
                        const int n = ++calls;
                        if (n == 1) {
                            first_request_body = std::string{req_json};
                            return {200,
                                    R"({"choices":[{"message":{"content":"","tool_calls":[{"id":"call_1","type":"function","function":{"name":"write_file","arguments":"{\"path\":\"/scripts/main.luau\",\"content\":\"function onTouch(p)\\n  if p:isOwner() then object:playSound(\\\"bell\\\") end\\nend\"}"}}]}}]})",
                                    ""};
                        }
                        return {200,
                                R"({"choices":[{"message":{"content":"Wrote an owner-only bell script on touch."}}]})",
                                ""};
                    });

    things::ScriptRequest ask{
        .thing = ThingId{7},
        .action = things::ScriptAction::AskAi,
        .prompt = "Ring a bell when the owner touches this.",
    };
    const auto working = desk.handle(PeerId{1}, PersonId{10}, 11, ask, allow_owner(PersonId{10}));
    EXPECT_EQ(working.state.ai_status, things::ScriptAiStatus::Working);

    const auto finished = wait_for_ai(desk);
    ASSERT_EQ(finished.size(), 1U);
    EXPECT_EQ(finished[0].request_id, 11U);
    EXPECT_EQ(finished[0].state.ai_status, things::ScriptAiStatus::Ready);
    EXPECT_NE(finished[0].state.ai_proposed_source.find("playSound"), std::string::npos);
    EXPECT_FALSE(finished[0].state.is_running);  // Never auto-publishes!
    EXPECT_NE(first_request_body.find("<UNTRUSTED_DATA"), std::string::npos);
}

TEST(ScriptDeskTest, AiAgentSelfRepairsSyntaxErrorsAndRespectsHourlyRateLimit) {
    scripting::ScriptEngine engine{{}};
    std::atomic<int> calls{0};
    ScriptAiConfig cfg;
    cfg.max_tool_rounds = 3;
    cfg.max_requests_per_hour = 1;
    ScriptDesk desk(engine, cfg, [&](const ScriptAiConfig&, std::string_view) -> ScriptAiHttpResult {
        if (++calls == 1) {
            return {200,
                    R"({"choices":[{"message":{"content":"```luau\nfunction onTouch(\n```"}}]})", ""};
        }
        return {200,
                R"({"choices":[{"message":{"content":"Fixed syntax:\n```luau\nfunction onTouch(p)\n  object:playSound(\"click\")\nend\n```"}}]})",
                ""};
    });

    const auto access = allow_owner(PersonId{10});
    things::ScriptRequest ask{.thing = ThingId{8}, .action = things::ScriptAction::AskAi, .prompt = "Click"};
    const auto first = desk.handle(PeerId{1}, PersonId{10}, 20, ask, access);
    EXPECT_EQ(first.state.ai_status, things::ScriptAiStatus::Working);

    const auto finished = wait_for_ai(desk);
    ASSERT_EQ(finished.size(), 1U);
    EXPECT_EQ(calls.load(), 2);
    EXPECT_EQ(finished[0].state.ai_status, things::ScriptAiStatus::Ready);
    EXPECT_NE(finished[0].state.ai_proposed_source.find("click"), std::string::npos);

    // Second request in same hour hits hourly cap.
    const auto limited = desk.handle(PeerId{1}, PersonId{10}, 21, ask, access);
    EXPECT_EQ(limited.state.ai_status, things::ScriptAiStatus::Error);
    EXPECT_NE(limited.state.ai_reply.find("allowance"), std::string::npos);
}

TEST(ScriptDeskTest, DISABLED_LiveNexusProjectsAiGeneratesCompilingScript) {
    auto cfg = ScriptAiConfig::from_environment();
    if (cfg.resolve_token().empty()) { GTEST_SKIP() << "No local AI token configured."; }
    ScriptAiAgent agent(cfg);
    scripting::ScriptWorkspace ws;
    ws.set_object_json(R"({"id":101,"hold":"Loose","interactable":true})");
    const auto reply = agent.run({
        .prompt = "Write a minimal helicopter cyclic stick script using setGimbal(20, 20, 10, 4) in onSpawn and send('cyclic', a) in onJointChanged.",
        .history = {},
        .workspace = std::move(ws),
    });
    EXPECT_TRUE(reply.ok) << reply.text;
    EXPECT_FALSE(reply.proposed_source.empty());
    EXPECT_FALSE(scripting::ScriptChecker::has_errors(reply.diagnostics));
}

}  // namespace
}  // namespace vw::server
