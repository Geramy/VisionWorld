#pragma once

namespace vw::client {

/// How large the small map is and how much it shows. HudSpots has where it hangs.
struct MapLook {
    /// 10 degrees across, as wide as a fist at arm's length.
    static constexpr float kRadiusMetres = 0.153F;
    /// Larger than on other maps, as a headset draws fewer pixels this far from the middle.
    static constexpr float kMarkSize = 1.7F;
    /// How far the mark for north, which sits on the rim, stands out.
    static constexpr float kMarkMetres = 0.027F;
    /// Folded, it is a button of 3 degrees.
    static constexpr float kButtonMetres = 0.046F;
    static constexpr float kFoldSeconds = 0.2F;

    /// How much land fits between the middle and the rim.
    static constexpr float kReachMetres = 360.0F;
};

}  // namespace vw::client
