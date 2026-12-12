#pragma once

namespace vw::client {

/// How large the small map is and how much it shows. HudSpots has where it hangs.
struct MapLook {
    /// 10 degrees across, as wide as a fist at arm's length.
    static constexpr float kRadiusMetres = 0.153F;
    /// Larger than on other maps, as a headset draws fewer pixels this far from the middle.
    static constexpr float kMarkSize = 1.4F;
    /// How far the mark for north, which sits on the rim, stands out.
    static constexpr float kMarkMetres = 0.022F;
    /// Folded, it is a button of 2.6 degrees.
    static constexpr float kButtonMetres = 0.04F;
    static constexpr float kFoldSeconds = 0.2F;

    /// How much land fits between the middle and the rim.
    static constexpr float kReachMetres = 160.0F;
};

}  // namespace vw::client
