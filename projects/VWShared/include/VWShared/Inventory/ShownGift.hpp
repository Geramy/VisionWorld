#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Inventory/EntryKind.hpp>
#include <VWShared/Inventory/GiftId.hpp>

#include <cstdint>
#include <string>

namespace vw::inventory {

/// Something that waits until the player takes it or not, as they are told.
struct ShownGift {
    [[nodiscard]] bool operator==(const ShownGift&) const = default;

    GiftId id{};
    PersonId giver{};
    std::string giver_name{};
    /// The first of what is in it.
    EntryKind kind = EntryKind::Thing;
    std::string name{};
    /// How many folders and items there are.
    std::uint32_t count = 0;
};

}  // namespace vw::inventory
