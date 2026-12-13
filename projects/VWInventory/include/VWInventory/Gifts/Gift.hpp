#pragma once

#include <VWShared/Core/Ids.hpp>
#include <VWShared/Inventory/Entry.hpp>
#include <VWShared/Inventory/GiftId.hpp>

#include <vector>

namespace vw::inventory {

/// Things on the way from one person to another. They wait apart from both inventories, so
/// nothing is lost or doubled whenever a server or a connection stops.
struct Gift {
    [[nodiscard]] bool operator==(const Gift&) const = default;

    GiftId id{};
    PersonId giver{};
    /// Who has to say yes or no.
    PersonId receiver{};
    /// The giver does not have it any more, as it may not be copied.
    bool is_moved = false;
    /// It was not wanted, and goes back to its giver.
    bool is_back = false;
    /// As the giver had them, with ids of their own. A folder comes before what is in it,
    /// and the outermost lie in the top.
    std::vector<Entry> entries{};
};

/// What a gift is after it was not wanted. Only for one that `is_moved`; a copy goes away.
[[nodiscard]] inline Gift sent_back(Gift gift) {
    gift.receiver = gift.giver;
    gift.is_back = true;
    return gift;
}

}  // namespace vw::inventory
