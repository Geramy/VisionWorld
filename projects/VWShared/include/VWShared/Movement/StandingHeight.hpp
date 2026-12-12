#pragma once

#include <VWShared/Terrain/TerrainChunk.hpp>

namespace vw {

/// The water carries those who are out of their depth, this far below its surface.
inline constexpr float kSwimmersDepthMetres = 1.0F;

/// Where the feet of someone are who stands, or swims, above land of height `land`.
[[nodiscard]] constexpr float standing_height(float land) {
    constexpr auto kSwimming = kSeaLevelMetres - kSwimmersDepthMetres;
    return land > kSwimming ? land : kSwimming;
}

}  // namespace vw
