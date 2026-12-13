#pragma once

#include <VWShared/Inventory/Entry.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace vw::inventory {

/// An entry as its owner is told. Its content and the folder it was thrown away from are
/// left out.
struct ShownEntry {
    [[nodiscard]] bool operator==(const ShownEntry&) const = default;

    Entry entry{};
    /// Empty when the owner made it, or nobody knows any more.
    std::string maker{};
    /// The name of its folder, only for what a search found.
    std::string lies_in{};
};

/// A folder on the way to the open one.
struct FolderStep {
    [[nodiscard]] bool operator==(const FolderStep&) const = default;

    EntryId folder{};
    std::string name{};
};

/// A part of what a headset looks at, or what changed about it.
struct InventoryPage {
    [[nodiscard]] bool operator==(const InventoryPage&) const = default;

    /// The number that the headset gave to this look. Pages of an earlier one are too late.
    std::uint32_t look = 0;
    /// Of the whole inventory. It grows with every change.
    std::uint64_t version = 0;
    /// Whatever came before for this look no longer holds.
    bool starts_over = false;
    /// Nothing is missing any more.
    bool is_complete = false;
    /// To the open folder, which comes last. Empty for the top and for a search. Only
    /// filled in when it starts over.
    std::vector<FolderStep> path{};
    /// New or changed.
    std::vector<ShownEntry> put{};
    std::vector<EntryId> gone{};
};

}  // namespace vw::inventory
