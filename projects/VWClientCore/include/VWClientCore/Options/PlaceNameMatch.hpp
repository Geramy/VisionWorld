#pragma once

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace vw::client {

/// Match a known place name allowing a single transcription error. Callers handle ties.
[[nodiscard]] inline int place_name_distance(std::string_view query, std::string_view name) {
    const auto sound_key = [](std::string key) {
        // Two common speech substitutions for a place ending in “shore”.
        for (const auto ending : {std::string_view{"ssure"}, std::string_view{"sure"}}) {
            if (key.ends_with(ending)) {
                key.replace(key.size() - ending.size(), ending.size(), "shore");
                break;
            }
        }
        return key;
    };
    const auto normalize = [](std::string_view text) {
        std::string key;
        while (!text.empty()) {
            if (text.starts_with("\xe2\x80\x99") || text.starts_with("\xe2\x80\x98")) {
                text.remove_prefix(3);
                continue;
            }
            const auto ch = static_cast<unsigned char>(text.front());
            if (ch >= 128 || std::isalnum(ch)) { key += static_cast<char>(std::tolower(ch)); }
            text.remove_prefix(1);
        }
        return key;
    };
    const auto left = normalize(query);
    const auto right = normalize(name);
    if (left == right) { return 0; }
    if (left.size() >= 7 && sound_key(left) == sound_key(right)) { return 1; }
    if (left.size() < 5 || right.size() < 5 ||
        left.size() > right.size() + 1 || right.size() > left.size() + 1) { return 2; }
    const std::string_view longer = left.size() >= right.size() ? left : right;
    const std::string_view shorter = left.size() >= right.size() ? right : left;
    std::size_t at = 0;
    while (at < shorter.size() && shorter[at] == longer[at]) { ++at; }
    const auto skip = longer.size() == shorter.size() && at < shorter.size() ? at + 1 : at;
    return shorter.substr(skip) == longer.substr(at + 1) ? 1 : 2;
}

}  // namespace vw::client
