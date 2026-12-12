#pragma once

#include <VWShared/Core/Ids.hpp>

#include <algorithm>
#include <cstdint>

namespace vw::land {

/// Two people, in either order.
struct FriendPair {
    [[nodiscard]] static FriendPair of(PersonId one, PersonId other) {
        return {.low = std::min(one, other), .high = std::max(one, other)};
    }

    [[nodiscard]] bool includes(PersonId person) const { return low == person || high == person; }
    [[nodiscard]] bool operator==(const FriendPair&) const = default;

    /// Only good for a hash: different pairs may share it.
    [[nodiscard]] std::uint64_t packed() const {
        return static_cast<std::uint64_t>(low) * 0x9E37'79B9'7F4A'7C15U ^
               static_cast<std::uint64_t>(high);
    }

    PersonId low{};
    PersonId high{};
};

}  // namespace vw::land
