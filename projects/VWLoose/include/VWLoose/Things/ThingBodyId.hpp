#pragma once

#include <VWPhysics/Core/Handles.hpp>
#include <VWShared/Core/Ids.hpp>

#include <cstdint>
#include <optional>

namespace vw::loose {

/// Maps a 64-bit persistent `ThingId` (which carries a 16-bit server prefix in production
/// Postgres IDs, e.g. `(server << 48) | seq`) into a 31-bit `physics::BodyId` in
/// `[1, 0x7FFF'FFFF]` that never collides with `People::kFirstBody` (`0x8000'0000`).
[[nodiscard]] constexpr std::optional<physics::BodyId> body_id_of(ThingId id) {
    const auto raw = static_cast<std::uint64_t>(id);
    if (raw == 0) {
        return std::nullopt;
    }
    const auto low = static_cast<std::uint32_t>(raw & 0x7FFF'FFFFULL);
    if (low == 0) {
        return std::nullopt;
    }
    return physics::BodyId{low};
}

}  // namespace vw::loose
