#pragma once

#include <VWClientCore/Inventory/InventoryView.hpp>
#include <VWShared/Packets/Inventory/VWGiftsPacket.hpp>
#include <VWShared/Packets/Inventory/VWInventoryContentPacket.hpp>
#include <VWShared/Packets/Inventory/VWInventoryLookPacket.hpp>
#include <VWShared/Packets/Inventory/VWInventoryPagePacket.hpp>

#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace vw::client {

/// What the server has told this player about what they look at in their inventory.
class KnownInventory {
public:
    void operator()(const packets::VWInventoryPagePacket& packet);
    void operator()(const packets::VWGiftsPacket& packet) {
        gifts_ = packet.gifts();
        ++changes_;
    }
    void operator()(const packets::VWInventoryContentPacket& packet) {
        contents_.push_back(packet);
    }

    /// The packet that asks for it. What is known stays until the first answer comes.
    [[nodiscard]] packets::VWInventoryLookPacket look_at(const inventory::InventoryLook& what);

    /// Only what the server tells: the path, the entries and how far they have arrived.
    [[nodiscard]] InventoryView view() const;
    [[nodiscard]] bool is_complete() const { return is_complete_; }
    /// Grows with every change to view().
    [[nodiscard]] std::uint64_t change_count() const { return changes_; }

    /// The contents that came since the last call.
    [[nodiscard]] std::vector<packets::VWInventoryContentPacket> take_contents() {
        return std::exchange(contents_, {});
    }

private:
    std::uint32_t looks_ = 0;
    inventory::InventoryLook wanted_{};
    inventory::InventoryLook shown_{};
    std::vector<inventory::FolderStep> path_;
    std::map<inventory::EntryId, inventory::ShownEntry> entries_;
    std::uint64_t version_ = 0;
    bool is_complete_ = false;
    std::vector<inventory::ShownGift> gifts_;
    std::uint64_t changes_ = 0;
    std::vector<packets::VWInventoryContentPacket> contents_;
};

}  // namespace vw::client
