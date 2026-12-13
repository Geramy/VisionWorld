#pragma once

#include <VWShared/Inventory/EntryId.hpp>
#include <VWShared/Inventory/EntryKind.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <string_view>

namespace vw::inventory {

/// The folders that everyone has. They are never stored, and nobody can rename, move or
/// throw them away. To add one, name it here with the next number.
struct HomeFolders {
    struct Home {
        EntryId id;
        /// What belongs in it.
        EntryKind holds;
        std::string_view name;
    };

    static constexpr EntryId kThings{1};
    static constexpr EntryId kTrash{9};
    /// What people make gets this number or a higher one.
    static constexpr std::uint64_t kFirstOwnId = 100;

    static constexpr std::array kAll{
        Home{kThings, EntryKind::Thing, "Things"},
        Home{EntryId{2}, EntryKind::Look, "Looks"},
        Home{EntryId{3}, EntryKind::Clothes, "Clothes"},
        Home{EntryId{4}, EntryKind::Picture, "Pictures"},
        Home{EntryId{5}, EntryKind::Note, "Notes"},
        Home{EntryId{6}, EntryKind::Place, "Places"},
        Home{EntryId{7}, EntryKind::Script, "Scripts"},
        Home{EntryId{8}, EntryKind::Scan, "Scans"},
        Home{kTrash, EntryKind::Folder, "Trash"},
    };

    /// Null for any other folder.
    [[nodiscard]] static constexpr const Home* find(EntryId id) {
        const auto* found = std::ranges::find(kAll, id, &Home::id);
        return found == kAll.end() ? nullptr : found;
    }

    /// Where things of this kind go when nobody says where.
    [[nodiscard]] static constexpr EntryId for_kind(EntryKind kind) {
        const auto* found = std::ranges::find(kAll, kind, &Home::holds);
        return kind == EntryKind::Folder || found == kAll.end() ? kTop : found->id;
    }
};

}  // namespace vw::inventory
