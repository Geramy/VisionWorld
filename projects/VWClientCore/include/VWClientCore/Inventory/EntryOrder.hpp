#pragma once

#include <VWShared/Inventory/InventoryPage.hpp>

#include <string_view>
#include <vector>

namespace vw::client {

/// How a folder is shown: folders first, then as the player likes.
struct EntryOrder {
    enum class By { Name, Newest, Kind };

    static void sort(std::vector<inventory::ShownEntry>& entries, By by);
    /// As people sort: "chair 2" before "Chair 10".
    [[nodiscard]] static bool is_before(std::string_view one, std::string_view other);
};

}  // namespace vw::client
