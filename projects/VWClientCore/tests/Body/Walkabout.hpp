#pragma once

#include "PlaneGround.hpp"

#include <VWClientCore/Body/BodyMotion.hpp>
#include <VWClientCore/Body/BoneFrames.hpp>

#include <cmath>

namespace vw::client {

/// Takes one body for a walk, as the server would move it.
class Walkabout {
public:
    static constexpr float kFrameSeconds = 1.0F / 90.0F;

    explicit Walkabout(std::uint64_t person = 1, PlaneGround ground = {0.0F, 0.0F}, float scale = 1.0F)
        : ground_(ground), motion_(BodyShape{}, person) {
        place_.scale = scale;
        step(0.0F, 0.0F);
    }

    /// From now on they do not go where they look, but this many radians to the left of it.
    void go_towards(float direction) { direction_ = direction; }

    /// Goes on for one frame, at `speed` and turning at `turn` radians a second.
    void step(float speed, float turn = 0.0F, float metres_up = 0.0F) {
        place_.yaw += turn * kFrameSeconds;
        place_.feet.x -= std::sin(place_.yaw + direction_) * speed * kFrameSeconds;
        place_.feet.z -= std::cos(place_.yaw + direction_) * speed * kFrameSeconds;
        place_.feet.y = ground_.at(place_.feet.x, place_.feet.z).height + metres_up;
        motion_.advance({.place = place_, .metres_up = metres_up, .somebody = {}, .seconds = kFrameSeconds},
                        ground_);
    }
    void go(float speed, float seconds, float turn = 0.0F) {
        for (auto left = seconds; left > 0.0F; left -= kFrameSeconds) {
            step(speed, turn);
        }
    }
    void put_at(const avatar::Vector3& feet) {
        place_.feet = feet;
        step(0.0F);
    }

    /// Where the bone is in the world.
    [[nodiscard]] avatar::Vector3 bone(avatar::Bone bone) const {
        return place_.to_world(BoneFrames::place_of(bone, motion_.pose(), BodyShape{}));
    }
    /// How far the bone is above the ground below it.
    [[nodiscard]] float height(avatar::Bone which) const {
        const auto at = bone(which);
        return at.y - ground_.at(at.x, at.z).height;
    }

    [[nodiscard]] const BodyMotion& motion() const { return motion_; }
    [[nodiscard]] const BodyPlace& place() const { return place_; }

private:
    PlaneGround ground_;
    BodyPlace place_;
    float direction_ = 0.0F;
    BodyMotion motion_;
};

}  // namespace vw::client
