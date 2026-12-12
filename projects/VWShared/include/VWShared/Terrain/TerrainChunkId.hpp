#pragma once

#include <VWSchemas/common/Space_generated.h>

#include <compare>
#include <cstdint>

namespace vw {

/// Which square of land, counted from the world's origin across sectors.
struct TerrainChunkId {
    static constexpr std::int64_t kSizeMetres = 128;

    [[nodiscard]] static TerrainChunkId containing(const wire::WorldPosition& position);

    /// The corner with the lowest x and z, at height 0.
    [[nodiscard]] wire::WorldPosition corner() const;

    /// False when the chunk lies beyond the last sector.
    [[nodiscard]] bool is_valid() const;

    [[nodiscard]] auto operator<=>(const TerrainChunkId&) const = default;

    std::int64_t x = 0;
    std::int64_t z = 0;
};

}  // namespace vw
