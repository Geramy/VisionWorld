#pragma once

#include <VWShared/Terrain/TerrainMap.hpp>

#include <cstddef>

namespace vw::bot {

/// Finds out whether the land a bot was given can be right.
class LandCheck {
public:
    /// A bot must have all land this close, once things have settled.
    static constexpr double kNearMetres = 128.0;

    /// How many pairs of neighbours do not meet along their shared side.
    [[nodiscard]] static std::size_t count_gaps(const TerrainMap& land);

    /// How many chunks both know in the same version, but with other heights.
    [[nodiscard]] static std::size_t count_differences(const TerrainMap& a, const TerrainMap& b);

    /// True when all land within kNearMetres is there.
    [[nodiscard]] static bool surrounds(const TerrainMap& land, const wire::WorldPosition& position);
};

}  // namespace vw::bot
