#pragma once

#include <VWInventory/Rules/InventoryEdits.hpp>
#include <VWInventory/Storage/InventoryStamp.hpp>
#include <VWShared/Core/Ids.hpp>

#include <cstdint>
#include <vector>

namespace vw::inventory {

/// What a store keeps for one request, whole or not at all.
struct InventoryChange {
    PersonId owner{};
    /// Nothing is kept unless the stored inventory is still at this one.
    InventoryStamp before{};
    InventoryStamp after{};
    /// The last id that was given out.
    std::uint64_t last_id = 0;
    InventoryEdits edits{};
    /// Contents that an item let go of. They can go when nobody else has them.
    std::vector<ContentHash> released{};
};

}  // namespace vw::inventory
