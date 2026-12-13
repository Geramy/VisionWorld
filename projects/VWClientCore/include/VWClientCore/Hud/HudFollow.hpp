#pragma once

#include <VWClientCore/View/HeadPose.hpp>

namespace vw::client {

/// Takes things along with the player's head without fixing them to it.
///
/// They hang on the horizon, so looking down at them brings them nearer to the middle of the
/// view. For someone who lies back, the way they look takes the horizon's place. They stay
/// where they are for small turns, for larger ones the further the player looks down, so that
/// even the outermost can be looked at. Then they come after, softly.
class HudFollow {
public:
    /// Which way they face, in the player's room.
    struct Way {
        float yaw = 0.0F;
        float pitch = 0.0F;
    };

    /// Call once a frame.
    void update(const HeadPose& head, float seconds);

    [[nodiscard]] Way way() const;

private:
    /// Moves one angle towards where it should be, and stops there.
    class Spring {
    public:
        /// `error` is how far away that is, and may be as large as `rest` without moving
        /// anything. Never leaves more than `most`.
        void follow(float error, float rest, float most, float seconds);
        void jump_to(float angle);
        [[nodiscard]] float angle() const { return angle_; }

    private:
        float angle_ = 0.0F;
        float speed_ = 0.0F;
        bool is_moving_ = false;
    };

    void watch_lying(float pitch, float seconds);
    void move_horizon(float pitch, float seconds);

    bool lies_back_ = false;
    /// What stands for the horizon, before it is softened.
    float horizon_ = 0.0F;
    /// How long they have looked as if it were the other way round.
    float seconds_changed_ = 0.0F;
    Spring yaw_;
    Spring pitch_;
    bool has_begun_ = false;
};

}  // namespace vw::client
