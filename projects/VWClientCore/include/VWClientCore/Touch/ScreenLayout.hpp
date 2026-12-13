#pragma once

#include <VWClientCore/Hud/HudLayout.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>
#include <VWClientCore/Touch/ScreenEye.hpp>

namespace vw::client {

/// Puts the buttons and the map into a row at the bottom of a screen, between the thumbs,
/// and messages above it.
struct ScreenLayout {
    static constexpr float kMarginPoints = 12.0F;
    /// Narrow phones have all of them with smaller gaps.
    static constexpr auto kThingsInRow = SideButtons::kAll.size() + 1;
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
