#pragma once

#include <VWShared/Inventory/InventoryLook.hpp>
#include <VWShared/Inventory/InventoryPage.hpp>
#include <VWShared/Inventory/ShownGift.hpp>

#include <cstdint>
#include <variant>
#include <vector>

namespace vw::client {

/// What the player looks at in their inventory, at one moment.
struct InventoryView {
    [[nodiscard]] bool operator==(const InventoryView&) const = default;

    /// The open folder, or the top.
    [[nodiscard]] inventory::EntryId folder() const {
        return path.empty() ? inventory::kTop : path.back().folder;
    }
    [[nodiscard]] bool is_search() const {
        return std::holds_alternative<inventory::SearchFor>(what);
    }

    bool is_connected = false;
    /// The server does not know who the player is, so nothing can be kept for them.
    bool is_guest = false;
    inventory::InventoryLook what{};
    /// To the open folder, which comes last.
    std::vector<inventory::FolderStep> path{};
    /// By id, so in the order in which they were made.
    std::vector<inventory::ShownEntry> entries{};
    /// Everything has arrived.
    bool is_complete = false;
    std::uint64_t version = 0;
    /// What others gave and the player has not answered, whatever they look at.
    std::vector<inventory::ShownGift> gifts{};
};

}  // namespace vw::client
