#pragma once

#include <VWClientCore/Movement/Ray.hpp>
#include <VWClientCore/Touch/ScreenShape.hpp>
#include <VWClientCore/View/HeadPose.hpp>

#include <numbers>

namespace vw::client {

/// The eye that looks at the world through a screen. Dragging turns it. Its place is in a
/// room that has the player always in the middle.
class ScreenEye {
public:
    /// How wide the shorter side of the screen sees.
    static constexpr float kShortSideDegrees = 50.0F;
    /// The world turns this much further than the finger.
    static constexpr float kDragGain = 1.5F;
    static constexpr float kSteepest = 85.0F * std::numbers::pi_v<float> / 180.0F;

    /// `height` is that of the eyes over the floor, in metres.
    explicit ScreenEye(float height) : height_(height) {}

    void fit(const ScreenShape& screen) { screen_ = screen; }
    [[nodiscard]] const ScreenShape& screen() const { return screen_; }

    /// The finger moved this many points to the right and down.
    void drag(float right, float down);
    /// Right-stick axes from -1 to 1, with the time since the last picture in seconds.
    void turn_with_stick(float right, float up, float seconds, float speed = 1.0F);
    /// In radians, to the left.
    void face(float yaw) { yaw_ = yaw; }

    [[nodiscard]] HeadPose pose() const { return {0.0F, height_, 0.0F, yaw_, pitch_}; }
    /// What lies under a spot of the screen, in the room.
    [[nodiscard]] Ray through(const ScreenSpot& spot) const;

    /// How many points something has on the screen that is as wide as it is far away.
    [[nodiscard]] float points_per_unit() const;

private:
    ScreenShape screen_;
    float height_;
    float yaw_ = 0.0F;
    float pitch_ = 0.0F;
};

}  // namespace vw::client
