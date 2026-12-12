#pragma once

#include <VWSchemas/common/Space_generated.h>

namespace vw::client {

/// What one eye sees of the player's view: a window in front of it, as tangents of the angles
/// to its edges. All are counted from the middle outwards and are positive.
struct EyeWindow {
    /// Where the eye is in the view, and which way it looks: to the right, up and back.
    wire::Vec3 place;
    wire::Vec3 right{1, 0, 0};
    wire::Vec3 up{0, 1, 0};
    wire::Vec3 back{0, 0, 1};

    float to_left = 1.0F;
    float to_right = 1.0F;
    float to_top = 1.0F;
    float to_bottom = 1.0F;

    /// Whether the eye sees something `yaw` to the left and `pitch` upwards of the middle of
    /// the view, at least `margin` inside the edges. All angles are in radians.
    [[nodiscard]] bool sees(float yaw, float pitch, float metres, float margin) const;

    [[nodiscard]] bool operator==(const EyeWindow& other) const;
};

}  // namespace vw::client
