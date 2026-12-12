#pragma once

#include <algorithm>
#include <iterator>
#include <utility>
#include <vector>

namespace vw::land {

/// What a request does to one kind of record: the new state of some, and the keys
/// of those that are gone. The rules only compute it; keeping it is up to others.
template <typename Record>
struct Changes {
    using Key = typename Record::Key;

    [[nodiscard]] bool empty() const { return put.empty() && gone.empty(); }

    /// `later` wins where both name the same record.
    void append(Changes later) {
        std::erase_if(put, [&](const Record& record) { return later.names(record.key()); });
        std::erase_if(gone, [&](const Key& key) { return later.names(key); });
        put.insert(put.end(), std::make_move_iterator(later.put.begin()),
                   std::make_move_iterator(later.put.end()));
        gone.insert(gone.end(), later.gone.begin(), later.gone.end());
    }

    [[nodiscard]] bool names(const Key& key) const {
        return std::ranges::find(gone, key) != gone.end() ||
               std::ranges::any_of(put, [&](const Record& record) { return record.key() == key; });
    }

    std::vector<Record> put;
    std::vector<Key> gone;
};

}  // namespace vw::land
