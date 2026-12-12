#pragma once

#include <cmath>

namespace vw::client {

/// How high the floor under the player's eyes is. The feet take every bump, and the
/// view glides over them, because eyes that jolt make people feel sick.
class ViewHeight {
public:
    /// At once, for when the player begins somewhere.
    void put(float height);

    /// Moves on by one frame. `feet` is the height of the ground and `even` the same
    /// without small bumps.
    void follow(float feet, float even, float scale, float seconds);
    /// In the air, where only the jump moves the view.
    void fly(float height, float metres_per_second);

    [[nodiscard]] float metres() const { return height_; }

private:
    float height_ = 0.0F;
    float rising_ = 0.0F;
    float wanted_ = 0.0F;
    float climbing_ = 0.0F;
};

}  // namespace vw::client
