#pragma once

#include <VWClientCore/View/HeadPose.hpp>

namespace vw::client {

/// Takes things along with the player's head without fixing them to it.
///
/// They keep their place in the view whichever way it looks, up and down too. Small turns of the
/// head move nothing, so one can look at them without chasing them. After larger ones they come
/// along softly. As they hang below the middle, a head that tips down comes nearer to them: they
/// stay in their place in the room until it is far below them.
class HudFollow {
public:
    /// Which way they face, in the player's room.
    struct Way {
        float yaw = 0.0F;
        float pitch = 0.0F;
    };

    /// Call once a frame. While things are `held`, because the player looks for them or uses
    /// them, they also wait for a head that turns aside.
    void update(const HeadPose& head, float seconds, bool is_held = false);

    [[nodiscard]] Way way() const;

private:
    /// Moves one angle towards where it should be, and stops there.
    class Spring {
    public:
        /// `error` is how far away that is, and may be as large as `rest` without moving
        /// anything. Never leaves more than `most`.
        void follow(float error, float rest, float most, float stiffness, float seconds);
        void jump_to(float angle);
        [[nodiscard]] float angle() const { return angle_; }

    private:
        float angle_ = 0.0F;
        /// What it was last allowed to leave.
        float most_ = 0.0F;
        float speed_ = 0.0F;
        bool is_moving_ = false;
    };

    Spring yaw_;
    Spring pitch_;
    /// The pitch of a head that looks straight ahead.
    float level_ = 0.0F;
    bool is_far_below_ = false;
    bool has_begun_ = false;
};

}  // namespace vw::client
