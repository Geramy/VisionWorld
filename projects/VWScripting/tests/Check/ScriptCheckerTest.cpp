#include <VWScripting/Check/ScriptChecker.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <string_view>

namespace vw::scripting {
namespace {

bool has_code(const std::vector<ScriptDiagnostic>& list, std::string_view code) {
    return std::ranges::any_of(list, [&](const ScriptDiagnostic& d) { return d.code == code; });
}

TEST(ScriptCheckerTest, AcceptsCleanHelicopterScript) {
    const auto diags = ScriptChecker::check(R"(
        local lift = 0.0
        function onJointChanged(a, b)
            lift = a
            object:setRotorControls(lift, 0, 0, 0)
        end
    )");
    EXPECT_TRUE(diags.empty());
}

TEST(ScriptCheckerTest, ReportsSyntaxErrorWithLineNumber) {
    const auto diags = ScriptChecker::check("local x = 1\nfunction broken(\n");
    ASSERT_FALSE(diags.empty());
    EXPECT_TRUE(ScriptChecker::has_errors(diags));
    EXPECT_EQ(diags[0].code, "E001");
    EXPECT_GE(diags[0].line, 2);
}

TEST(ScriptCheckerTest, CatchesStaleActionAfterWait) {
    const auto diags = ScriptChecker::check(R"(
        local open = false
        function onTouch(player)
            open = true
            wait(3)
            object:moveTo(0, 0, 0, 1)
        end
    )");
    EXPECT_FALSE(ScriptChecker::has_errors(diags));
    EXPECT_TRUE(has_code(diags, "W001"));
}

TEST(ScriptCheckerTest, AllowsActionAfterWaitWhenSharedStateRechecked) {
    const auto diags = ScriptChecker::check(R"(
        local run = 0
        function onTouch(player)
            run += 1
            local mine = run
            wait(3)
            if run == mine then
                object:moveTo(0, 0, 0, 1)
            end
        end
    )");
    EXPECT_FALSE(has_code(diags, "W001"));
}

TEST(ScriptCheckerTest, CatchesAttachWithoutDetachGuardOrValidPoint) {
    const auto diags = ScriptChecker::check(R"(
        function onTouch(player)
            object:attachTo(player, "unicorn_horn")
            player:showHud("middle_nowhere", "hud", "hi")
        end
    )");
    EXPECT_TRUE(has_code(diags, "W002"));
    EXPECT_TRUE(has_code(diags, "W003"));
    EXPECT_TRUE(has_code(diags, "W004"));
}

TEST(ScriptCheckerTest, CatchesEndlessLoopWithoutWait) {
    const auto diags = ScriptChecker::check(R"(
        function onSpawn()
            while true do
                local x = 1
            end
        end
    )");
    EXPECT_TRUE(has_code(diags, "W005"));
}

TEST(ScriptCheckerTest, AllowsWhileTrueWithWait) {
    const auto diags = ScriptChecker::check(R"(
        function onSpawn()
            while true do
                wait(1)
            end
        end
    )");
    EXPECT_FALSE(has_code(diags, "W005"));
}

}  // namespace
}  // namespace vw::scripting
