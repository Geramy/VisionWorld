#pragma once

#include <VWInventory/Gifts/Gift.hpp>
#include <VWInventory/Storage/InventoryStamp.hpp>
#include <VWShared/Inventory/Entry.hpp>

#include <cstdint>
#include <vector>

namespace vw::inventory {

/// All that a store knows of one person's inventory.
struct StoredInventory {
    InventoryStamp stamp{};
    std::uint64_t last_id = 0;
    std::vector<Entry> entries{};
    /// What waits for this person's yes or no.
    std::vector<Gift> gifts{};
};

}  // namespace vw::inventory
