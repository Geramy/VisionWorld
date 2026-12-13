#pragma once

#include <VWClientCore/Map/LandSurvey.hpp>
#include <VWClientCore/Map/LargeMap.hpp>

#include <optional>

namespace vw::client {

/// The large map in one frame.
struct LargeMapMoment {
    const LargeMap& map;
    /// The far land that has arrived. Null when nothing came since the last frame.
    const LandSurvey::Tiles* new_tiles;
    /// The place that the player marked. The small map shows it too.
    std::optional<wire::WorldPosition> mark;

    [[nodiscard]] bool is_open() const { return map.is_open(); }
};

}  // namespace vw::client
