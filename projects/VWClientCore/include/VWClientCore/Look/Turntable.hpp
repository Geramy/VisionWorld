#pragma once

#include <VWClientCore/Body/BodyMath.hpp>

namespace vw::client {

/// Swings a figure slowly from one side to the other, so that its face stays in sight, until
/// the player turns it. Then it stays as they leave it.
class Turntable {
public:
    /// It begins turned that far, in radians, and goes as far to the other side.
    explicit Turntable(float swing = body::degrees(35.0F)) : swing_(swing), angle_(swing) {}

    /// In radians. The side that the player sees goes to the right.
    void turn(float angle);
    void advance(float seconds);

    /// From facing the player, between -pi and pi.
    [[nodiscard]] float angle() const { return angle_; }

private:
    float swing_;
    float angle_;
    float seconds_ = 0.0F;
    bool is_held_ = false;
};

}  // namespace vw::client
