#include <VWScripting/Workspace/ScriptWorkspace.hpp>

#include <gtest/gtest.h>

namespace vw::scripting {
namespace {

TEST(ScriptWorkspaceTest, RejectsPathTraversalAndReadOnlyWrites) {
    ScriptWorkspace ws;
    EXPECT_FALSE(ScriptWorkspace::normalize_path("../etc/passwd").has_value());
    EXPECT_FALSE(ScriptWorkspace::normalize_path("/scripts/../object.json").has_value());
    EXPECT_FALSE(ws.write_file("/object.json", "{}").ok);
    EXPECT_FALSE(ws.write_file("/logs/console.log", "hi").ok);
    EXPECT_FALSE(ws.write_file("/docs/ScriptGuide.md", "hi").ok);
    EXPECT_FALSE(ws.delete_file("/object.json").ok);
}

TEST(ScriptWorkspaceTest, SupportsWriteEditSearchDeleteRestoreAndUndo) {
    ScriptWorkspace ws;
    ws.set_object_json(R"({"id":42,"hold":"Loose"})");
    ws.set_console_log("line1: started");

    ASSERT_TRUE(ws.write_file("/scripts/main.luau", "local speed = 5\nfunction loop(dt)\nend\n").ok);
    EXPECT_EQ(ws.main_source(), "local speed = 5\nfunction loop(dt)\nend\n");

    ASSERT_TRUE(ws.edit_file("/scripts/main.luau", "speed = 5", "speed = 12").ok);
    EXPECT_NE(ws.main_source().find("speed = 12"), std::string::npos);

    const auto hits = ws.search_files("speed = 12", "/scripts");
    ASSERT_EQ(hits.size(), 1U);
    EXPECT_EQ(hits[0].path, "/scripts/main.luau");
    EXPECT_EQ(hits[0].line, 1);

    const auto slice = ws.open_file("/scripts/main.luau", 1, 2);
    ASSERT_TRUE(slice.has_value());
    EXPECT_EQ(*slice, "1: local speed = 12\n2: function loop(dt)");

    ASSERT_TRUE(ws.undo().ok);
    EXPECT_NE(ws.main_source().find("speed = 5"), std::string::npos);

    ASSERT_TRUE(ws.delete_file("/scripts/main.luau").ok);
    EXPECT_FALSE(ws.open_file("/scripts/main.luau").has_value());

    ASSERT_TRUE(ws.restore_file("/scripts/main.luau").ok);
    EXPECT_NE(ws.main_source().find("speed = 5"), std::string::npos);
}

TEST(ScriptWorkspaceTest, RunsScriptCheckerOnWorkspaceFile) {
    ScriptWorkspace ws;
    ASSERT_TRUE(ws.write_file("/scripts/main.luau", "function onSpawn()\nwhile true do end\nend\n").ok);
    const auto diags = ws.check("/scripts/main.luau");
    ASSERT_FALSE(diags.empty());
    EXPECT_EQ(diags[0].code, "W005");
}

}  // namespace
}  // namespace vw::scripting
