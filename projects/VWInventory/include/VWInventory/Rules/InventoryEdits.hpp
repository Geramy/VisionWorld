#pragma once

#include <VWLand/Core/Changes.hpp>
#include <VWShared/Inventory/Entry.hpp>
#include <VWShared/Inventory/SmallContent.hpp>

#include <vector>

namespace vw::inventory {

/// What one request does to an inventory.
struct InventoryEdits {
    land::Changes<Entry> entries{};
    /// What new or changed items need and nobody may have stored yet.
    std::vector<SmallContent> contents{};
};

}  // namespace vw::inventory
