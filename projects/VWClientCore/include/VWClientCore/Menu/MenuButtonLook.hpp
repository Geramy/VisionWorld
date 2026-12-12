#pragma once

#include <VWClientCore/Map/MapLook.hpp>

namespace vw::client {

/// How large the menu's button is and where it is in the view: right below the small map.
struct MenuButtonLook {
    static constexpr float kYaw = MapLook::kYaw;
    /// So far below the map that a look at either never counts for the other.
    static constexpr float kPitch = MapLook::kPitch - 9.2F * MapLook::kDegree;
    static constexpr float kMetres = MapLook::kMetres;
    /// 2.6 degrees across, like the folded map. Eyes need at least 1.4, which is 60 points.
    static constexpr float kRadiusMetres = 0.04F;
};

}  // namespace vw::client
