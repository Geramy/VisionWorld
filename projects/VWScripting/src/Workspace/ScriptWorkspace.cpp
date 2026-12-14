#include <VWScripting/Workspace/ScriptWorkspace.hpp>

#include <algorithm>
#include <sstream>

namespace vw::scripting {
namespace {

constexpr std::string_view kObjectJsonPath = "/object.json";
constexpr std::string_view kConsoleLogPath = "/logs/console.log";
constexpr std::string_view kGuidePath = "/docs/ScriptGuide.md";
constexpr std::string_view kMainScriptPath = "/scripts/main.luau";

bool is_safe_segment(std::string_view seg) {
    if (seg.empty() || seg == "." || seg == "..") { return false; }
    return std::ranges::all_of(seg, [](unsigned char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
               c == '_' || c == '-' || c == '.';
    });
}

std::string slice_lines(const std::string& text, int start_line, int end_line) {
    const int from = std::max(1, start_line);
    std::istringstream in(text);
    std::ostringstream out;
    std::string line;
    int num = 0;
    while (std::getline(in, line)) {
        ++num;
        if (num < from) { continue; }
        if (end_line > 0 && num > end_line) { break; }
        if (out.tellp() > 0) { out << '\n'; }
        out << num << ": " << line;
    }
    return out.str();
}

}  // namespace

ScriptWorkspace::ScriptWorkspace() {
    scripts_.emplace(std::string{kMainScriptPath}, "");
}

void ScriptWorkspace::set_object_json(std::string json) { object_json_ = std::move(json); }
void ScriptWorkspace::set_console_log(std::string log) { console_log_ = std::move(log); }
void ScriptWorkspace::set_guide_text(std::string guide) { guide_text_ = std::move(guide); }

std::optional<std::string> ScriptWorkspace::normalize_path(std::string_view raw) {
    if (raw.empty() || raw.size() > 160 || raw.front() != '/') { return std::nullopt; }
    if (raw == "/") { return std::string{"/"}; }
    std::string out;
    std::size_t pos = 1;
    while (pos < raw.size()) {
        const auto slash = raw.find('/', pos);
        const auto seg = slash == std::string_view::npos ? raw.substr(pos) : raw.substr(pos, slash - pos);
        if (!is_safe_segment(seg)) { return std::nullopt; }
        out.push_back('/');
        out.append(seg);
        if (slash == std::string_view::npos) { break; }
        pos = slash + 1;
        if (pos == raw.size()) { return std::nullopt; }
    }
    return out;
}

bool ScriptWorkspace::is_writable_path(std::string_view normalized) {
    const bool in_scripts = normalized.starts_with("/scripts/") && normalized.ends_with(".luau");
    const bool in_shared = normalized.starts_with("/shared/") && normalized.ends_with(".luau");
    return (in_scripts || in_shared) && normalized.find('/', 9) == std::string_view::npos;
}

const std::string* ScriptWorkspace::find_content(const std::string& normalized) const {
    if (normalized == kObjectJsonPath) { return &object_json_; }
    if (normalized == kConsoleLogPath) { return &console_log_; }
    if (normalized == kGuidePath) { return &guide_text_; }
    if (const auto it = scripts_.find(normalized); it != scripts_.end()) { return &it->second; }
    return nullptr;
}

std::vector<std::string> ScriptWorkspace::list_files(std::string_view prefix) const {
    const auto norm = normalize_path(prefix);
    if (!norm) { return {}; }
    std::vector<std::string> all{std::string{kObjectJsonPath}, std::string{kConsoleLogPath},
                                 std::string{kGuidePath}};
    for (const auto& [path, _] : scripts_) { all.push_back(path); }
    std::ranges::sort(all);
    if (*norm == "/") { return all; }
    const std::string dir_prefix = *norm + "/";
    std::vector<std::string> filtered;
    for (const auto& p : all) {
        if (p == *norm || p.starts_with(dir_prefix)) { filtered.push_back(p); }
    }
    return filtered;
}

std::optional<std::string> ScriptWorkspace::open_file(std::string_view path, int start_line,
                                                      int end_line) const {
    const auto norm = normalize_path(path);
    if (!norm) { return std::nullopt; }
    const auto* content = find_content(*norm);
    if (content == nullptr) { return std::nullopt; }
    if (start_line <= 1 && end_line <= 0) { return *content; }
    return slice_lines(*content, start_line, end_line);
}

std::vector<ScriptWorkspace::SearchHit> ScriptWorkspace::search_files(std::string_view query,
                                                                      std::string_view prefix) const {
    std::vector<SearchHit> hits;
    if (query.empty()) { return hits; }
    for (const auto& path : list_files(prefix)) {
        const auto* content = find_content(path);
        if (content == nullptr) { continue; }
        std::istringstream in(*content);
        std::string line;
        int num = 0;
        while (std::getline(in, line)) {
            ++num;
            if (line.find(query) != std::string::npos) {
                hits.push_back({path, num, line});
                if (hits.size() >= 64) { return hits; }
            }
        }
    }
    return hits;
}

void ScriptWorkspace::push_undo(std::string path, std::optional<std::string> previous) {
    if (undo_.size() >= kMaxUndoDepth) { undo_.erase(undo_.begin()); }
    undo_.push_back({std::move(path), std::move(previous)});
}

ScriptWorkspace::ToolOutcome ScriptWorkspace::write_file(std::string_view path, std::string content) {
    const auto norm = normalize_path(path);
    if (!norm || !is_writable_path(*norm)) { return {false, "Path is read-only or invalid."}; }
    if (content.size() > kMaxFileBytes) { return {false, "Script exceeds 32 KiB limit."}; }
    const auto it = scripts_.find(*norm);
    if (it == scripts_.end() && scripts_.size() >= kMaxScripts) {
        return {false, "Object already has the maximum number of scripts."};
    }
    push_undo(*norm, it == scripts_.end() ? std::nullopt : std::optional{it->second});
    scripts_[*norm] = std::move(content);
    trash_.erase(*norm);
    return {true, "Wrote " + *norm};
}

ScriptWorkspace::ToolOutcome ScriptWorkspace::edit_file(std::string_view path, std::string_view old_text,
                                                        std::string_view new_text) {
    const auto norm = normalize_path(path);
    if (!norm || !is_writable_path(*norm)) { return {false, "Path is read-only or invalid."}; }
    if (old_text.empty()) { return {false, "old_text must not be empty."}; }
    const auto it = scripts_.find(*norm);
    if (it == scripts_.end()) { return {false, "File does not exist."}; }
    const auto pos = it->second.find(old_text);
    if (pos == std::string::npos) { return {false, "old_text not found in " + *norm}; }
    if (it->second.find(old_text, pos + old_text.size()) != std::string::npos) {
        return {false, "old_text matches multiple places; provide more context."};
    }
    std::string updated = it->second;
    updated.replace(pos, old_text.size(), new_text);
    if (updated.size() > kMaxFileBytes) { return {false, "Edited script exceeds 32 KiB limit."}; }
    push_undo(*norm, it->second);
    it->second = std::move(updated);
    return {true, "Edited " + *norm};
}

ScriptWorkspace::ToolOutcome ScriptWorkspace::delete_file(std::string_view path) {
    const auto norm = normalize_path(path);
    if (!norm || !is_writable_path(*norm)) { return {false, "Path is read-only or invalid."}; }
    const auto it = scripts_.find(*norm);
    if (it == scripts_.end()) { return {false, "File does not exist."}; }
    push_undo(*norm, it->second);
    trash_[*norm] = std::move(it->second);
    scripts_.erase(it);
    return {true, "Moved " + *norm + " to trash."};
}

ScriptWorkspace::ToolOutcome ScriptWorkspace::restore_file(std::string_view path) {
    const auto norm = normalize_path(path);
    if (!norm || !is_writable_path(*norm)) { return {false, "Invalid path."}; }
    const auto it = trash_.find(*norm);
    if (it == trash_.end()) { return {false, "File is not in trash."}; }
    push_undo(*norm, std::nullopt);
    scripts_[*norm] = std::move(it->second);
    trash_.erase(it);
    return {true, "Restored " + *norm};
}

ScriptWorkspace::ToolOutcome ScriptWorkspace::undo() {
    if (undo_.empty()) { return {false, "Nothing to undo."}; }
    auto last = std::move(undo_.back());
    undo_.pop_back();
    if (last.previous) {
        scripts_[last.path] = std::move(*last.previous);
        trash_.erase(last.path);
    } else {
        scripts_.erase(last.path);
    }
    return {true, "Undid change to " + last.path};
}

std::vector<ScriptDiagnostic> ScriptWorkspace::check(std::string_view path) const {
    const auto content = open_file(path);
    if (!content) {
        return {{ScriptDiagnostic::Severity::Error, "E000", 0, 0, "Script file not found."}};
    }
    return ScriptChecker::check(*content);
}

std::string ScriptWorkspace::main_source() const {
    if (const auto it = scripts_.find(std::string{kMainScriptPath}); it != scripts_.end()) {
        return it->second;
    }
    return {};
}

}  // namespace vw::scripting
