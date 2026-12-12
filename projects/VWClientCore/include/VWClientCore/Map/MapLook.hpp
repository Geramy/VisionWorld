#pragma once

namespace vw::client {

/// How large the small map is and how much it shows. HudSpots has where it hangs.
struct MapLook {
    /// 12 degrees across, as wide as a fist at arm's length and half of another.
    static constexpr float kRadiusMetres = 0.19F;
    /// How far the mark for north, which sits on the rim, stands out.
    static constexpr float kMarkMetres = 0.019F;
    /// Folded, it is a button of 2.6 degrees.
    static constexpr float kButtonMetres = 0.04F;
    static constexpr float kFoldSeconds = 0.2F;

    /// How much land fits between the middle and the rim.
    static constexpr float kReachMetres = 160.0F;
};

}  // namespace vw::client
