#pragma once

#include <VWInventory/Gifts/Gift.hpp>
#include <VWLand/Core/Changes.hpp>
#include <VWShared/Inventory/Entry.hpp>
#include <VWShared/Inventory/SmallContent.hpp>

#include <optional>
#include <vector>

namespace vw::inventory {

/// What one request does to an inventory.
struct InventoryEdits {
    land::Changes<Entry> entries{};
    /// What new or changed items need and nobody may have stored yet.
    std::vector<SmallContent> contents{};
    /// A gift that begins to wait, one that the owner took, or one that they do not want.
    std::optional<Gift> given{};
    std::optional<Gift> taken{};
    std::optional<Gift> refused{};
};

}  // namespace vw::inventory
