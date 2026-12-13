#include <VWClientCore/Inventory/EntryOrder.hpp>

#include <VWShared/Text/LetterCase.hpp>

#include <algorithm>
#include <cstddef>
#include <string>
#include <tuple>

namespace vw::client {
namespace {

bool is_digit(char letter) { return letter >= '0' && letter <= '9'; }

/// Puts the length in front of each number, so that plain comparing sorts by value.
std::string key_of(std::string_view name) {
    const auto lowered = LetterCase::lowered(name);
    std::string key;
    for (std::size_t at = 0; at < lowered.size();) {
        if (!is_digit(lowered[at])) {
            key += lowered[at++];
            continue;
        }
        while (at + 1 < lowered.size() && lowered[at] == '0' && is_digit(lowered[at + 1])) {
            ++at;
        }
        const auto from = at;
        while (at < lowered.size() && is_digit(lowered[at])) {
            ++at;
        }
        // Names are at most 64 bytes long, so the length stays below the letters.
        key += '0';
        key += static_cast<char>(at - from);
        key.append(lowered, from, at - from);
    }
    return key;
}

}  // namespace

bool EntryOrder::is_before(std::string_view one, std::string_view other) {
    return std::tuple{key_of(one), one} < std::tuple{key_of(other), other};
}

void EntryOrder::sort(std::vector<inventory::ShownEntry>& entries, By by) {
    struct Row {
        std::string key;
        std::size_t place = 0;
    };
    std::vector<Row> rows;
    rows.reserve(entries.size());
    for (std::size_t i = 0; i < entries.size(); ++i) {
        rows.push_back({.key = key_of(entries[i].entry.name), .place = i});
    }
    std::ranges::sort(rows, [&](const Row& one, const Row& other) {
        const auto& a = entries[one.place].entry;
        const auto& b = entries[other.place].entry;
        if (a.is_folder() != b.is_folder()) {
            return a.is_folder();
        }
        if (by == By::Newest && a.changed_at != b.changed_at) {
            return a.changed_at > b.changed_at;
        }
        if (by == By::Kind && a.kind != b.kind) {
            return a.kind < b.kind;
        }
        return std::tie(one.key, a.name, a.id) < std::tie(other.key, b.name, b.id);
    });
    std::vector<inventory::ShownEntry> sorted;
    sorted.reserve(entries.size());
    for (const auto& row : rows) {
        sorted.push_back(std::move(entries[row.place]));
    }
    entries = std::move(sorted);
}

}  // namespace vw::client
