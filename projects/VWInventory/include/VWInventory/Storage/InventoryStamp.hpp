#pragma once

#include <cstdint>

namespace vw::inventory {

/// Which state of an inventory is meant. Two servers could both make version 8, but they
/// never give it the same mark.
struct InventoryStamp {
    [[nodiscard]] bool operator==(const InventoryStamp&) const = default;

    /// Counts up by one with every change. 0 for someone who never had anything.
    std::uint64_t version = 0;
    /// A random number.
    std::uint64_t mark = 0;
};

}  // namespace vw::inventory
