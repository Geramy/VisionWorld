#pragma once

#include <VWSchemas/common/Space_generated.h>

#include <compare>
#include <cstdint>

namespace vw::server {

/// One square of the ground, counted from the world's origin across sectors.
struct InterestCell {
    static constexpr float kSizeMetres = 32.0F;

    [[nodiscard]] static InterestCell containing(const wire::WorldPosition& position);

    /// Row by row, and from west to east within a row.
    [[nodiscard]] auto operator<=>(const InterestCell&) const = default;

    std::int64_t z = 0;
    std::int64_t x = 0;
};

}  // namespace vw::server
