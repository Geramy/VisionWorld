#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Inventory/ContentHash.hpp>
#include <VWShared/Inventory/EntryId.hpp>
#include <VWShared/Inventory/EntryKind.hpp>
#include <VWShared/Inventory/Rights.hpp>
#include <VWShared/Land/Term.hpp>

#include <optional>
#include <string>

namespace vw::inventory {

/// A folder or an item in the inventory of a person. What is in an item lies elsewhere,
/// under its hash.
struct Entry {
    using Key = EntryId;

    [[nodiscard]] EntryId key() const { return id; }
    [[nodiscard]] bool is_folder() const { return kind == EntryKind::Folder; }
    [[nodiscard]] bool operator==(const Entry&) const = default;

    EntryId id{};
    /// The folder that it lies in.
    EntryId folder = kTop;
    EntryKind kind = EntryKind::Folder;
    std::string name{};
    land::Time made_at{};
    land::Time changed_at{};
    PersonId maker{};
    /// What the owner may do.
    Rights allowed = Rights::all();
    /// What whoever gets it from the owner may do, always part of `allowed`.
    Rights next_owner = Rights::all();
    std::optional<ContentHash> content{};
    /// The folder that it goes back to from the trash. Only for what was thrown away itself,
    /// not for what lies in it.
    std::optional<EntryId> thrown_from{};
};

}  // namespace vw::inventory
