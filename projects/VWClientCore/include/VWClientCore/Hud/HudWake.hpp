#pragma once

namespace vw::client {

/// Lets the row in the view rest, small and faint, until the player dips their head towards
/// it. No app learns where the eyes look, but heads go along a little.
class HudWake {
public:
    /// Call once a frame. `pitch` is how far above the horizon of HudFollow the player looks.
    /// `has_news` wakes it too, for messages that hang beside the row.
    void update(float pitch, float seconds, bool has_news = false);

    /// 0 at rest and 1 awake, changing softly.
    [[nodiscard]] float amount() const;

private:
    /// How the player holds their head when they look ahead.
    float usual_pitch_ = 0.0F;
    float seconds_above_ = 0.0F;
    float progress_ = 0.0F;
    bool is_awake_ = false;
    bool has_begun_ = false;
};

}  // namespace vw::client
