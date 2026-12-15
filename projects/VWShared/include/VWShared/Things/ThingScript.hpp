#pragma once

#include <VWShared/Core/Ids.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace vw::things {

inline constexpr std::size_t kMaxScriptBytes = 32 * 1024;
inline constexpr std::size_t kMaxScriptPromptBytes = 2048;
inline constexpr std::size_t kMaxScriptHistoryEntries = 12;
inline constexpr std::size_t kMaxScriptConsoleLines = 64;
inline constexpr std::size_t kMaxScriptDiagnostics = 32;
inline constexpr std::size_t kMaxScriptReplyBytes = 4096;

enum class ScriptAction : std::uint8_t {
    Load = 0,
    Check = 1,
    SaveAndRun = 2,
    Stop = 3,
    AskAi = 4,
    Undo = 5,
};

[[nodiscard]] constexpr bool is_valid(ScriptAction action) {
    return static_cast<std::uint8_t>(action) <= static_cast<std::uint8_t>(ScriptAction::Undo);
}

enum class ScriptAiStatus : std::uint8_t {
    Idle = 0,
    Working = 1,
    Ready = 2,
    Error = 3,
};

[[nodiscard]] constexpr bool is_valid(ScriptAiStatus status) {
    return static_cast<std::uint8_t>(status) <= static_cast<std::uint8_t>(ScriptAiStatus::Error);
}

struct ScriptDiagnosticWire {
    bool is_error = true;
    std::string code;
    std::int32_t line = 0;
    std::int32_t column = 0;
    std::string message;

    [[nodiscard]] bool operator==(const ScriptDiagnosticWire&) const = default;
};

struct ScriptRequest {
    ThingId thing{};
    ScriptAction action = ScriptAction::Load;
    std::string source{};
    std::string prompt{};
    std::vector<std::string> history{};

    [[nodiscard]] bool operator==(const ScriptRequest&) const = default;
};

struct ScriptState {
    ThingId thing{};
    bool can_edit = false;
    bool is_running = false;
    bool can_undo = false;
    std::string source;
    std::vector<ScriptDiagnosticWire> diagnostics;
    std::vector<std::string> console;
    std::uint32_t cpu_micros = 0;
    std::uint32_t memory_bytes = 0;
    ScriptAiStatus ai_status = ScriptAiStatus::Idle;
    std::string ai_reply;
    std::string ai_proposed_source;
    std::string notice;

    [[nodiscard]] bool operator==(const ScriptState&) const = default;
};

}  // namespace vw::things
