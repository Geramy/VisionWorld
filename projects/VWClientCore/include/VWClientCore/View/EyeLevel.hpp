#pragma once

#include <atomic>
#include <optional>

namespace vw::client {

/// Brings the player's eyes to the height of their avatar's, whether they sit or stand
/// and however tall they are. Lifts the whole view by a fixed amount, so to crouch,
/// to lean and to hop still look the way they feel.
class EyeLevel {
public:
    /// In metres, for an avatar of life size.
    explicit EyeLevel(float avatars_eyes) : avatars_eyes_(avatars_eyes) {}

    /// Moves on by one frame. `eyes` is how high the player has them in their room
    /// while they look straight ahead. Nothing is measured or changed while they walk.
    void follow(float eyes, bool is_walking, float seconds);

    /// For when the player, or their floor, is at another height than before. Any
    /// thread may ask.
    void measure_again() { is_asked_ = true; }

    void set_scale(float scale) { scale_ = scale; }

    /// How far the view is above the player's own.
    [[nodiscard]] float lift() const { return lift_; }
    [[nodiscard]] float avatars_eyes() const { return avatars_eyes_ * scale_; }

    /// The player's height, once after each measurement.
    [[nodiscard]] std::optional<float> take_measured();

private:
    /// How long the head has kept its height.
    struct Stillness {
        float lowest;
        float highest;
        float seconds = 0.0F;
        /// Height times seconds.
        float sum = 0.0F;
    };

    void measure(float eyes, float seconds);

    float avatars_eyes_;
    float scale_ = 1.0F;
    float lift_ = 0.0F;
    std::atomic<bool> is_asked_{true};
    bool is_measuring_ = false;
    std::optional<float> players_eyes_;
    std::optional<float> news_;
    std::optional<Stillness> still_;
};

}  // namespace vw::client
