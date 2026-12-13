#pragma once

namespace vw::client {

/// Lets the row in the view rest, a little smaller and fainter, until the player uses it or a
/// message hangs there. Moving the head never wakes it, and no app learns where the eyes look.
class HudWake {
public:
    /// Call once a frame.
    void update(bool is_wanted, float seconds);

    /// 0 at rest and 1 awake, changing softly.
    [[nodiscard]] float amount() const;

private:
    float seconds_left_ = 0.0F;
    float progress_ = 0.0F;
};

}  // namespace vw::client
