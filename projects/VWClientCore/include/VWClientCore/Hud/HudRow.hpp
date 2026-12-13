#pragma once

namespace vw::client {

/// A line of round things beside each other, low in the middle of the view.
struct HudRow {
    /// Of its middle, in radians upwards of the view's.
    float pitch = 0.0F;
    /// How much higher things are the further out they are, in radians for a radian times a
    /// radian: eyes tire when they look down and aside at once.
    float rise = 0.0F;
    /// Between two things, in radians.
    float gap = 0.0F;
    float metres = 1.75F;
    /// How much it comes up while it is awake; see HudWake.
    float lift = 0.0F;
};

}  // namespace vw::client
