#pragma once

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Body/HandJoints.hpp>
#include <VWClientCore/World/PlayerStance.hpp>
#include <VWShared/Avatar/TrackedBody.hpp>

#include <optional>

namespace vw::client {

/// Guesses where the body of the player is, whose headset only knows the head. It stays where
/// it is when they look aside or lean, and follows with a few steps when they turn or walk
/// away. All places are in the player's room, where 0 looks along -z.
class BodyUnderHead {
public:
    struct Head {
        /// The middle between the eyes.
        avatar::Vector3 eyes;
        /// From a head that looks along -z.
        avatar::Rotation turn;
    };
    struct Moment {
        Head head;
        /// How high the eyes are when the player stands or sits upright.
        float usual_eyes = 0.0F;
        /// Where they walk to, which way the room has been turned. Empty while they stand.
        std::optional<float> walks_towards;
        float seconds = 0.0F;
    };
    void advance(const Moment& moment);

    /// The place on the ground below the body, and which way it faces.
    [[nodiscard]] PlayerStance stance() const { return {place_.x, place_.z, yaw_, 0.0F}; }

    struct Hands {
        std::optional<HandJoints> left;
        std::optional<HandJoints> right;
    };
    /// How the player holds themselves, `lift` higher than they are in the room. The head may
    /// be newer than that of the last advance(). Does not know how the room is turned.
    [[nodiscard]] avatar::TrackedBody body(const Head& head, const Hands& hands, float lift) const;

private:
    void turn(float head_yaw, const Moment& moment);
    void step(const avatar::Vector3& neck, const Moment& moment);

    bool is_found_ = false;
    avatar::Vector3 place_;
    float yaw_ = 0.0F;
    bool is_turning_ = false;
    float aside_seconds_ = 0.0F;
};

}  // namespace vw::client
