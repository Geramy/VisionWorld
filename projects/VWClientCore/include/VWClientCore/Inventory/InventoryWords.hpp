#pragma once

#include <VWClientCore/Inventory/InventoryOutcome.hpp>
#include <VWShared/Land/Refusal.hpp>

#include <string>

namespace vw::client {

/// What the app says about the inventory, in English. The app translates it.
struct InventoryWords {
    /// Why something was not done.
    [[nodiscard]] static std::string about(land::Refusal why);
    /// Empty when it was done.
    [[nodiscard]] static std::string about(const InventoryOutcome& outcome);
};

}  // namespace vw::client
