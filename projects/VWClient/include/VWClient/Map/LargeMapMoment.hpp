#pragma once

#include <VWClientCore/Map/CityMap.hpp>
#include <VWClientCore/Map/LandSurvey.hpp>
#include <VWClientCore/Map/LargeMap.hpp>
#include <VWShared/Land/OwnArea.hpp>

#include <cstdint>
#include <optional>
#include <span>

namespace vw::client {

/// The large map in one frame.
struct LargeMapMoment {
    const LargeMap& map;
    /// The far land that has arrived. Null when nothing came since the last frame.
    const LandSurvey::Tiles* new_tiles;
    /// Who may claim what, when that has changed since the last frame.
    const CityMap* new_cities;
    /// The place that the player marked. The small map shows it too.
    std::optional<wire::WorldPosition> mark;
    /// All land of the player and their groups. Both maps show it, too.
    std::span<const land::OwnArea> own_land{};
    /// Differs whenever own_land does.
    std::uint32_t own_land_version = 0;

    [[nodiscard]] bool is_open() const { return map.is_open(); }
};

}  // namespace vw::client
