#pragma once

#include <VWShared/Hud/HudPoints.hpp>

namespace vw::client {

/// What the player chose for the small map. The app remembers it.
class MapSettings {
public:
    /// "-ShowMap NO" at launch hides it.
    [[nodiscard]] static bool is_shown();

    /// In which corner of the view. "-MapPoint top_left" at launch moves it.
    [[nodiscard]] static HudPoint point();

    /// Whether only the button is there.
    [[nodiscard]] static bool is_folded();
    static void set_folded(bool is_folded);
};

}  // namespace vw::client
