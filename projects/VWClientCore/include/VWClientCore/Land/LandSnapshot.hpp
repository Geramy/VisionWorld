#pragma once

#include <VWShared/Terrain/TerrainMap.hpp>

#include <cstdint>

namespace vw::client {

/// All land that has arrived at one moment. Copies are cheap: the chunks themselves
/// are shared.
struct LandSnapshot {
    /// Changes with every connection.
    std::uint32_t visit = 0;
    /// The place drawn at the centre.
    wire::WorldPosition origin{};
    TerrainMap chunks;

    /// Whether there is land everywhere within `metres` of a place, given in metres
    /// from the origin.
    [[nodiscard]] bool reaches(float x, float z, float metres) const;
};

}  // namespace vw::client
