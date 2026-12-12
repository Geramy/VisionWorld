#pragma once

#include <VWClientCore/View/Glide.hpp>
#include <VWClientCore/View/HeadPose.hpp>

namespace vw::client {

/// Where something hangs in the player's room. It faces the player and stands upright.
struct FollowedPlace {
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
    /// The direction from the player to it; see HeadPose.
    float yaw = 0.0F;
    float pitch = 0.0F;
};

/// Keeps something near the same part of the view without fixing it to the head. It
/// hangs still in the room while the head moves a little or turns towards it, and
/// glides after the head when that turns or walks away.
class HeadFollower {
public:
    /// In radians and metres. Directions are seen from where the head faces, so a
    /// negative yaw is to the right.
    struct Settings {
        float yaw = 0.0F;
        float pitch = 0.0F;
        float metres = 1.75F;

        /// It hangs still while it is seen within `still_radius` of this direction.
        float still_yaw = 0.0F;
        float still_pitch = 0.0F;
        float still_radius = 0.25F;
        /// The head may also move this far.
        float still_metres = 0.12F;

        /// It never hangs lower or higher than this, seen from the head.
        float lowest = -0.35F;
        float highest = 0.7F;
        /// Longer glides more slowly.
        float glide_seconds = 0.3F;
    };

    explicit HeadFollower(const Settings& settings);

    /// Moves on by one frame.
    const FollowedPlace& follow(const HeadPose& head, float seconds);

    [[nodiscard]] const FollowedPlace& place() const { return place_; }

private:
    void turn(const HeadPose& head, float seconds);
    void carry(const HeadPose& head, float seconds);

    Settings settings_;
    /// The direction it hangs in, as yaw and pitch, and where the head was for it.
    Glide<2> direction_;
    Glide<3> centre_;
    bool is_turning_ = false;
    bool is_carried_ = false;
    bool has_begun_ = false;
    FollowedPlace place_;
};

}  // namespace vw::client
