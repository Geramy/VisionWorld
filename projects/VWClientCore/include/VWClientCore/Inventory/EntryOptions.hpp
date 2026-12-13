#pragma once

#include <VWShared/Inventory/Entry.hpp>

#include <span>
#include <string_view>
#include <vector>

namespace vw::client {

enum class EntryOption {
    Open,
    /// To the place that is saved in it.
    GoThere,
    /// In the world, in front of the player.
    PlaceIt,
    Rename,
    Move,
    Copy,
    /// What the next owner may do.
    Rights,
    /// To a friend.
    GiveAway,
    ThrowAway,
    Restore,
    /// For good.
    Remove,
    EmptyTrash,
};

/// What the player can do with entries. Every way to reach them, such as holding on one or
/// pressing its button, offers this list and no other.
struct EntryOptions {
    /// In the order in which they are shown. `is_in_trash` says where the entry lies.
    [[nodiscard]] static std::vector<EntryOption> of(const inventory::Entry& entry,
                                                     bool is_in_trash);
    /// For several at once: only what works for each of them.
    [[nodiscard]] static std::vector<EntryOption> of(std::span<const inventory::Entry> entries,
                                                     bool is_in_trash);
    [[nodiscard]] static std::string_view name_of(EntryOption option);
};

}  // namespace vw::client
