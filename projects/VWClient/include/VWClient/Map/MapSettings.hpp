#pragma once

#include <VWSchemas/common/Space_generated.h>
#include <VWShared/Hud/HudPoints.hpp>

#include <optional>

namespace vw::client {

/// What the player chose for the maps. The app remembers it.
class MapSettings {
public:
    /// "-ShowMap NO" at launch hides it.
    [[nodiscard]] static bool is_shown();

    /// In which corner of the view. "-MapPoint top_left" at launch moves it.
    [[nodiscard]] static HudPoint point();

    /// Whether only the button is there.
    [[nodiscard]] static bool is_folded();
    static void set_folded(bool is_folded);

    /// The place that the player marked.
    [[nodiscard]] static std::optional<wire::WorldPosition> mark();
    static void set_mark(const std::optional<wire::WorldPosition>& place);
};

}  // namespace vw::client
