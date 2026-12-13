#pragma once

#include <VWClientCore/Hud/HudLayout.hpp>
#include <VWClientCore/Touch/ScreenEye.hpp>

namespace vw::client {

/// Puts what hangs in the view into the corners of a screen, where no thumb rests: buttons
/// in a column at the top left, the map at the top right, messages at the bottom.
struct ScreenLayout {
    static constexpr float kMarginPoints = 12.0F;
    /// Below the camera or a bar of the system.
    static constexpr float kMarginBelowSystem = 6.0F;
    static constexpr float kGapPoints = 10.0F;
    /// Wide enough for a finger.
    static constexpr float kButtonPoints = 22.0F;
    static constexpr float kMapPoints = 52.0F;
    /// Makes the rows of options as high as a finger needs.
    static constexpr float kOptionScale = 0.8F;

    HudLayout layout;
    HudFrame frame;

    [[nodiscard]] static ScreenLayout of(const ScreenEye& eye);
};

}  // namespace vw::client
