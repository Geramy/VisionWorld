#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Inventory/InventoryLook.hpp>
#include <VWShared/Packets/Inventory/VWInventoryReadPacket.hpp>
#include <VWShared/Packets/Inventory/VWInventoryRequestPacket.hpp>

#include <cstdint>
#include <optional>
#include <set>
#include <variant>
#include <vector>

namespace vw::server {

/// What one headset shows of its owner's inventory, and what it was told.
struct InventoryVisitor {
    using Waiting = std::variant<packets::VWInventoryRequestPacket, packets::VWInventoryReadPacket>;

    PersonId person{};
    /// Whether the office was asked for the inventory. Not before the person is stored.
    bool is_open = false;
    /// What was asked for before the inventory was there.
    std::vector<Waiting> waiting{};

    std::uint32_t look = 0;
    inventory::InventoryLook what{};
    /// The next page is the first one.
    bool starts_over = true;
    /// Everything in the folder was sent up to this one.
    inventory::EntryId sent_to{};
    bool is_complete = false;
    /// What may have changed in the folder since the last page.
    std::set<inventory::EntryId> changed{};
    TimePoint next_search_at{};

    /// The ledger's count of changes when the gifts were last sent.
    std::optional<std::uint64_t> gifts_shown{};
};

}  // namespace vw::server
