#pragma once

#include <VWLand/Core/Changes.hpp>
#include <VWLand/Core/Shelf.hpp>
#include <VWShared/Inventory/Entry.hpp>

#include <cstddef>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace vw::inventory {

/// All folders and items of one person. The folders that everyone has are part of it
/// without being stored.
class EntryTree {
public:
    /// Null for what does not exist, and for the folders that everyone has.
    [[nodiscard]] const Entry* find(EntryId id) const { return entries_.find(id); }
    /// How many there are without the folders that everyone has.
    [[nodiscard]] std::size_t size() const { return entries_.size(); }

    [[nodiscard]] bool is_folder(EntryId id) const;
    /// What lies in a folder, in the order in which it was made, without the folders that
    /// everyone has. The reference holds until the next change.
    [[nodiscard]] const std::set<EntryId>& children_of(EntryId folder) const;

    /// The folders on the way to `id` and `id` itself, without the top.
    [[nodiscard]] std::vector<EntryId> path_to(EntryId id) const;
    /// True when `id` is `folder` or lies in it, however deep.
    [[nodiscard]] bool is_within(EntryId id, EntryId folder) const;
    [[nodiscard]] bool is_in_trash(EntryId id) const;
    /// `id` and all that lies in it, every folder before what is in it.
    [[nodiscard]] std::vector<EntryId> all_within(EntryId id) const;
    /// How many folders lie in each other from `id` down. 0 for an item.
    [[nodiscard]] std::size_t height_of(EntryId id) const;

    /// Also for the folders that everyone has. Empty for the top.
    [[nodiscard]] std::string name_of(EntryId id) const;

    void apply(const land::Changes<Entry>& changes);

private:
    /// Empty for the top and for what does not exist.
    [[nodiscard]] std::optional<EntryId> folder_of(EntryId id) const;
    void forget(EntryId id);

    land::Shelf<Entry> entries_;
    std::unordered_map<EntryId, std::set<EntryId>, land::KeyHash> children_;
};

}  // namespace vw::inventory
