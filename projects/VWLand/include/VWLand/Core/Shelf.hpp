#pragma once

#include <VWLand/Core/Changes.hpp>
#include <VWLand/Core/KeyHash.hpp>

#include <cstddef>
#include <unordered_map>

namespace vw::land {

/// All records of one kind, found by key. A record has a `Key` type and `key()`.
template <typename Record>
class Shelf {
public:
    using Key = typename Record::Key;

    /// Null when there is none. The pointer stays good until the record is gone.
    [[nodiscard]] const Record* find(const Key& key) const {
        const auto found = records_.find(key);
        return found == records_.end() ? nullptr : &found->second;
    }

    [[nodiscard]] bool contains(const Key& key) const { return records_.contains(key); }
    [[nodiscard]] std::size_t size() const { return records_.size(); }

    const Record& put(const Record& record) {
        return records_.insert_or_assign(record.key(), record).first->second;
    }

    void remove(const Key& key) { records_.erase(key); }

    void apply(const Changes<Record>& changes) {
        for (const auto& record : changes.put) {
            put(record);
        }
        for (const auto& key : changes.gone) {
            remove(key);
        }
    }

    /// What would take `changes` back after `apply`.
    [[nodiscard]] Changes<Record> undo_of(const Changes<Record>& changes) const {
        Changes<Record> undo;
        const auto remember = [&](const Key& key) {
            if (const auto* record = find(key)) {
                undo.put.push_back(*record);
            } else {
                undo.gone.push_back(key);
            }
        };
        for (const auto& record : changes.put) {
            remember(record.key());
        }
        for (const auto& key : changes.gone) {
            remember(key);
        }
        return undo;
    }

    /// Everything on the shelf, as the changes that would fill an empty one.
    [[nodiscard]] Changes<Record> everything() const {
        Changes<Record> all;
        all.put.reserve(records_.size());
        for (const auto& [key, record] : records_) {
            all.put.push_back(record);
        }
        return all;
    }

    /// Calls `visit` with each record, in no particular order.
    template <typename Visit>
    void for_each(Visit&& visit) const {
        for (const auto& [key, record] : records_) {
            visit(record);
        }
    }

private:
    std::unordered_map<Key, Record, KeyHash> records_;
};

}  // namespace vw::land
