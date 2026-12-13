#pragma once

#include <VWClientCore/Body/BodyMath.hpp>
#include <VWClientCore/Body/BodyShape.hpp>
#include <VWClientCore/Body/FingerBends.hpp>
#include <VWShared/Avatar/TrackedHand.hpp>

#include <optional>

namespace vw::client {

/// The places of the joints of one real hand. Only places are used, as a headset turns its
/// joints in ways of its own.
struct HandJoints {
    avatar::Vector3 elbow;
    avatar::Vector3 wrist;
    /// The knuckle, the next two joints and the tip of each finger, from the index finger to
    /// the little one, and then of the thumb from its root.
    FingerBends::Joints fingers;

    /// As somebody else sees it, who has turned by `turn` at `place`.
    [[nodiscard]] HandJoints seen_from(const avatar::Vector3& place, const avatar::Rotation& turn) const;

    /// How the hand of an avatar does the same, wherever the joints are measured from. Empty
    /// for joints that cannot be a hand.
    [[nodiscard]] std::optional<avatar::TrackedHand> as_hand(BodyShape::Side side) const;
};

}  // namespace vw::client
