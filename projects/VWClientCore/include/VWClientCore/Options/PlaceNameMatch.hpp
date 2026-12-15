#pragma once

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace vw::client {

/// Match a known place name allowing a single transcription error. Callers handle ties.
[[nodiscard]] inline int place_name_distance(std::string_view query, std::string_view name) {
    const auto normalize = [](std::string_view text) {
        std::string key;
        for (const unsigned char ch : text) {
            if (ch >= 128 || std::isalnum(ch)) { key += static_cast<char>(std::tolower(ch)); }
        }
        return key;
    };
    const auto left = normalize(query);
    const auto right = normalize(name);
    if (left == right) { return 0; }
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
