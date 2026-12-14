#pragma once

#include <cctype>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace vw::server::detail {

struct ParsedToolCall {
    std::string id;
    std::string name;
    std::string arguments_json;
};

struct ParsedAiMessage {
    std::string content;
    std::vector<ParsedToolCall> tool_calls;
};

[[nodiscard]] inline std::string json_escape(std::string_view s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char ch : s) {
        const auto c = static_cast<unsigned char>(ch);
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) { out += ' '; } else { out.push_back(static_cast<char>(c)); }
        }
    }
    return out;
}

[[nodiscard]] inline std::string json_quote(std::string_view s) {
    return "\"" + json_escape(s) + "\"";
}

inline void skip_ws(std::string_view s, std::size_t& pos) {
    while (pos < s.size() && std::isspace(static_cast<unsigned char>(s[pos]))) { ++pos; }
}

[[nodiscard]] inline std::optional<std::string> parse_json_string(std::string_view s, std::size_t& pos) {
    skip_ws(s, pos);
    if (pos >= s.size() || s[pos] != '"') { return std::nullopt; }
    ++pos;
    std::string out;
    while (pos < s.size()) {
        const char ch = s[pos++];
        if (ch == '"') { return out; }
        if (ch == '\\' && pos < s.size()) {
            const char esc = s[pos++];
            switch (esc) {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/': out.push_back('/'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                case 'u':
                    if (pos + 4 <= s.size()) { pos += 4; }
                    out.push_back('?');
                    break;
                default: out.push_back(esc); break;
            }
        } else {
            out.push_back(ch);
        }
    }
    return std::nullopt;
}

inline bool skip_json_value(std::string_view s, std::size_t& pos) {
    skip_ws(s, pos);
    if (pos >= s.size()) { return false; }
    if (s[pos] == '"') { return parse_json_string(s, pos).has_value(); }
    if (s[pos] == '{' || s[pos] == '[') {
        const char open = s[pos];
        const char close = open == '{' ? '}' : ']';
        int depth = 0;
        while (pos < s.size()) {
            if (s[pos] == '"') {
                if (!parse_json_string(s, pos)) { return false; }
                continue;
            }
            if (s[pos] == open) { ++depth; }
            else if (s[pos] == close && --depth == 0) { ++pos; return true; }
            ++pos;
        }
        return false;
    }
    while (pos < s.size() && s[pos] != ',' && s[pos] != '}' && s[pos] != ']' &&
           !std::isspace(static_cast<unsigned char>(s[pos]))) {
        ++pos;
    }
    return true;
}

[[nodiscard]] inline std::optional<std::string> find_string_field(std::string_view obj,
                                                                  std::string_view key) {
    std::size_t pos = 0;
    skip_ws(obj, pos);
    if (pos >= obj.size() || obj[pos] != '{') { return std::nullopt; }
    ++pos;
    while (pos < obj.size()) {
        skip_ws(obj, pos);
        if (pos < obj.size() && obj[pos] == '}') { break; }
        const auto name = parse_json_string(obj, pos);
        if (!name) { break; }
        skip_ws(obj, pos);
        if (pos >= obj.size() || obj[pos] != ':') { break; }
        ++pos;
        skip_ws(obj, pos);
        if (*name == key) { return parse_json_string(obj, pos); }
        if (!skip_json_value(obj, pos)) { break; }
        skip_ws(obj, pos);
        if (pos < obj.size() && obj[pos] == ',') { ++pos; }
    }
    return std::nullopt;
}

[[nodiscard]] inline std::optional<std::string_view> find_object_field(std::string_view obj,
                                                                       std::string_view key) {
    std::size_t pos = 0;
    skip_ws(obj, pos);
    if (pos >= obj.size() || obj[pos] != '{') { return std::nullopt; }
    ++pos;
    while (pos < obj.size()) {
        skip_ws(obj, pos);
        if (pos < obj.size() && obj[pos] == '}') { break; }
        const auto name = parse_json_string(obj, pos);
        if (!name) { break; }
        skip_ws(obj, pos);
        if (pos >= obj.size() || obj[pos] != ':') { break; }
        ++pos;
        skip_ws(obj, pos);
        const std::size_t start = pos;
        if (!skip_json_value(obj, pos)) { break; }
        if (*name == key) { return obj.substr(start, pos - start); }
        skip_ws(obj, pos);
        if (pos < obj.size() && obj[pos] == ',') { ++pos; }
    }
    return std::nullopt;
}

[[nodiscard]] inline std::optional<ParsedAiMessage> parse_chat_completion(std::string_view json) {
    const auto choices = find_object_field(json, "choices");
    if (!choices || choices->empty() || choices->front() != '[') { return std::nullopt; }
    std::size_t pos = 1;
    skip_ws(*choices, pos);
    const std::size_t first_start = pos;
    if (!skip_json_value(*choices, pos)) { return std::nullopt; }
    const auto msg = find_object_field(choices->substr(first_start, pos - first_start), "message");
    if (!msg) { return std::nullopt; }

    ParsedAiMessage out;
    if (const auto c = find_string_field(*msg, "content")) { out.content = *c; }
    if (const auto calls = find_object_field(*msg, "tool_calls");
        calls && !calls->empty() && calls->front() == '[') {
        std::size_t cpos = 1;
        while (cpos < calls->size()) {
            skip_ws(*calls, cpos);
            if (cpos >= calls->size() || (*calls)[cpos] == ']') { break; }
            const std::size_t item_start = cpos;
            if (!skip_json_value(*calls, cpos)) { break; }
            const auto item = calls->substr(item_start, cpos - item_start);
            ParsedToolCall tc;
            if (const auto id = find_string_field(item, "id")) { tc.id = *id; }
            if (const auto fn = find_object_field(item, "function")) {
                if (const auto name = find_string_field(*fn, "name")) { tc.name = *name; }
                if (const auto args = find_string_field(*fn, "arguments")) { tc.arguments_json = *args; }
            }
            if (!tc.name.empty()) { out.tool_calls.push_back(std::move(tc)); }
            skip_ws(*calls, cpos);
            if (cpos < calls->size() && (*calls)[cpos] == ',') { ++cpos; }
        }
    }
    return out;
}

[[nodiscard]] inline std::optional<std::string> extract_luau_block(std::string_view text) {
    for (const std::string_view fence : {"```luau", "```lua", "```"}) {
        const auto start = text.find(fence);
        if (start == std::string_view::npos) { continue; }
        const auto nl = text.find('\n', start + fence.size());
        if (nl == std::string_view::npos) { continue; }
        const auto end = text.find("```", nl + 1);
        if (end == std::string_view::npos) { continue; }
        return std::string{text.substr(nl + 1, end - (nl + 1))};
    }
    return std::nullopt;
}

}  // namespace vw::server::detail
