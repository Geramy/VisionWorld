#pragma once

namespace vw::client {

/// Turns a figure slowly, so that it is seen from all sides, until the player turns it.
class Turntable {
public:
    /// In radians. The side that the player sees goes to the right.
    void turn(float angle);
    void advance(float seconds);

    /// From facing the player, between -pi and pi.
    [[nodiscard]] float angle() const { return angle_; }

private:
    /// First there is time to see the face.
    static constexpr float kFirstWait = 3.0F;
    static constexpr float kWaitAfterHand = 6.0F;

    float angle_ = 0.0F;
    float speed_ = 0.0F;
    float wait_ = kFirstWait;
};

}  // namespace vw::client
