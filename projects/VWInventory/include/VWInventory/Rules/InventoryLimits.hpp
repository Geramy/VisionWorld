#pragma once

#include <cstddef>

namespace vw::inventory {

struct InventoryLimits {
    /// Folders and items of one person, the trash included.
    std::size_t most_entries = 20'000;
    /// Folders within folders, counting those that everyone has.
    std::size_t most_depth = 16;
    /// Entries that one request can name.
    std::size_t most_at_once = 500;
};

}  // namespace vw::inventory
