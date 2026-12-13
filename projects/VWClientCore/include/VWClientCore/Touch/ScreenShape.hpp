#pragma once

namespace vw::client {

/// A place on a screen in points, from its top left corner.
struct ScreenSpot {
    float x = 0.0F;
    float y = 0.0F;
};

/// How large a screen is, in points, and how far its edges are covered by the camera,
/// round corners and the system's own signs.
struct ScreenShape {
    float width = 1.0F;
    float height = 1.0F;
    float safe_left = 0.0F;
    float safe_right = 0.0F;
    float safe_top = 0.0F;
    float safe_bottom = 0.0F;

    [[nodiscard]] bool operator==(const ScreenShape&) const = default;
};

}  // namespace vw::client
