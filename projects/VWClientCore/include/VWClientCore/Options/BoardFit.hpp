#pragma once

#include <VWClientCore/Hud/HudFrame.hpp>
#include <VWClientCore/View/HeadPose.hpp>

#include <optional>

namespace vw::client {

/// How large options look on a device, and whether they must keep to a part of its view.
struct BoardFit {
    /// In a headset, text is as large as in a window at the same distance.
    static constexpr float kUsualRadiansPerPoint = 1.0F / 1360.0F;

    /// The edges of a screen, beyond which nobody can touch anything.
    struct Screen {
        HeadPose eye;
        HudFrame frame;
    };

    float radians_per_point = kUsualRadiansPerPoint;
    std::optional<Screen> screen;
};

}  // namespace vw::client
