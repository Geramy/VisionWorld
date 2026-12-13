#pragma once

#include <VWShared/Avatar/Rotation.hpp>
#include <VWShared/Avatar/TrackedHand.hpp>
#include <VWShared/Avatar/Vector3.hpp>

#include <optional>

namespace vw::avatar {

/// What a headset knows about the body of its wearer in one moment. Places are metres for
/// a person of life size, in the axes of the skeleton, from the ground on which the body
/// stands. So nothing here says where in the world that is.
struct TrackedBody {
    /// Which way the body faces, as in VWMovePacket. The head may look elsewhere.
    float yaw = 0.0F;
    /// The middle between the eyes. VWMovePacket has the place on the ground below them, so
    /// someone who leans stands beside it.
    Vector3 eyes{};
    /// Against the body.
    Rotation head{};
    /// Empty while the cameras do not see it, or the wearer does not show it.
    std::optional<TrackedHand> left{};
    std::optional<TrackedHand> right{};

    friend bool operator==(const TrackedBody&, const TrackedBody&) = default;
};

}  // namespace vw::avatar
