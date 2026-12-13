#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Inventory/EntryId.hpp>
#include <VWShared/Land/Refusal.hpp>

#include <optional>

namespace vw::client {

/// What became of something that the player wanted of their inventory.
struct InventoryOutcome {
    [[nodiscard]] bool operator==(const InventoryOutcome&) const = default;

    [[nodiscard]] bool is_done() const { return !is_lost && !refusal; }

    /// The connection broke before the answer came, so it may have happened or not.
    bool is_lost = false;
    std::optional<land::Refusal> refusal{};
    /// What was made, or 0.
    inventory::EntryId made{};
    /// What was read.
    ByteBuffer content{};
};

}  // namespace vw::client
