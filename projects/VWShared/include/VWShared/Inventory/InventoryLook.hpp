#pragma once

#include <VWShared/Inventory/EntryId.hpp>

#include <string>
#include <variant>

namespace vw::inventory {

struct OpenFolder {
    [[nodiscard]] bool operator==(const OpenFolder&) const = default;

    EntryId folder = kTop;
};

/// All names with this text in them.
struct SearchFor {
    [[nodiscard]] bool operator==(const SearchFor&) const = default;

    std::string text{};
};

struct LookAway {
    [[nodiscard]] bool operator==(const LookAway&) const = default;
};

/// What a headset shows of the inventory. The server tells it about nothing else.
using InventoryLook = std::variant<LookAway, OpenFolder, SearchFor>;

}  // namespace vw::inventory
