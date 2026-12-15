#pragma once

#include <VWScripting/Check/ScriptChecker.hpp>

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace vw::scripting {

/// Virtual per-object file tree exposed to the in-world Script IDE and AI helper tool calls
/// (never touches host disk). Supports read-only metadata/logs/docs and writable scripts with
/// undo and a trash bin for restore.
class ScriptWorkspace {
public:
    static constexpr std::size_t kMaxFileBytes = 32 * 1024;
    static constexpr std::size_t kMaxScripts = 16;
    static constexpr std::size_t kMaxUndoDepth = 32;

    struct SearchHit {
        std::string path;
        int line = 0;
        std::string text;
    };

    struct ToolOutcome {
        bool ok = false;
        std::string message;
    };

    ScriptWorkspace();

    void set_object_json(std::string json);
    void set_console_log(std::string log);
    void set_guide_text(std::string guide);

    [[nodiscard]] std::vector<std::string> list_files(std::string_view prefix = "/") const;
    [[nodiscard]] std::optional<std::string> open_file(std::string_view path, int start_line = 1,
                                                       int end_line = 0) const;
    [[nodiscard]] std::vector<SearchHit> search_files(std::string_view query,
                                                      std::string_view prefix = "/") const;

    ToolOutcome write_file(std::string_view path, std::string content);
    ToolOutcome edit_file(std::string_view path, std::string_view old_text, std::string_view new_text);
    ToolOutcome delete_file(std::string_view path);
    ToolOutcome restore_file(std::string_view path);
    ToolOutcome undo();

    [[nodiscard]] std::vector<ScriptDiagnostic> check(std::string_view path = "/scripts/main.luau") const;
    [[nodiscard]] std::string main_source() const;
    [[nodiscard]] bool can_undo() const { return !undo_.empty(); }

    [[nodiscard]] static std::optional<std::string> normalize_path(std::string_view raw);
    [[nodiscard]] static bool is_writable_path(std::string_view normalized);

private:
    struct UndoEntry {
        std::string path;
        std::optional<std::string> previous;
    };

    void push_undo(std::string path, std::optional<std::string> previous);
    [[nodiscard]] const std::string* find_content(const std::string& normalized) const;

    std::string object_json_ = "{}";
    std::string console_log_;
    std::string guide_text_;
    std::map<std::string, std::string> scripts_;
    std::map<std::string, std::string> trash_;
    std::vector<UndoEntry> undo_;
};

}  // namespace vw::scripting
