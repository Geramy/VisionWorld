#pragma once

#include <VWScripting/Check/ScriptChecker.hpp>
#include <VWScripting/Workspace/ScriptWorkspace.hpp>
#include <VWServer/Scripting/ScriptAiConfig.hpp>
#include <VWServer/Scripting/ScriptAiTransport.hpp>

#include <string>
#include <vector>

namespace vw::server {

/// Runs a bounded multi-turn AI scripting session on a copy of an object's virtual
/// `ScriptWorkspace`, supporting OpenAI-style tool calls (`list_files`, `open_file`,
/// `search_files`, `edit_file`, `write_file`, `delete_file`, `restore_file`, `check`) and
/// automatic Luau compile/lint self-repair. Never auto-publishes.
class ScriptAiAgent {
public:
    struct Request {
        std::string prompt;
        std::vector<std::string> history;
        scripting::ScriptWorkspace workspace;
    };

    struct Reply {
        bool ok = false;
        std::string text;
        std::string proposed_source;
        std::vector<scripting::ScriptDiagnostic> diagnostics;
        int rounds_used = 0;
    };

    explicit ScriptAiAgent(ScriptAiConfig config,
                           ScriptAiPostFn post = ScriptAiTransport::post_json);

    [[nodiscard]] Reply run(Request request) const;
    [[nodiscard]] static std::string compact_api_guide();

private:
    ScriptAiConfig config_;
    ScriptAiPostFn post_;
};

}  // namespace vw::server
