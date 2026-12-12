#pragma once

#include <VWShared/Core/Ids.hpp>

#include <cstdint>

namespace vw::land {

/// Who blocked whom.
struct BlockKey {
    [[nodiscard]] bool operator==(const BlockKey&) const = default;

    /// Only good for a hash: different keys may share it.
    [[nodiscard]] std::uint64_t packed() const {
        return static_cast<std::uint64_t>(by) * 0x9E37'79B9'7F4A'7C15U ^
               static_cast<std::uint64_t>(whom);
    }

    PersonId by{};
    PersonId whom{};
};

}  // namespace vw::land
