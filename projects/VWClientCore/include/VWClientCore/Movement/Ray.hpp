#pragma once

#include <VWClientCore/View/HeadPose.hpp>
#include <VWSchemas/common/Space_generated.h>

namespace vw::client {

/// Where the player looked, in metres in their room.
struct Ray {
    [[nodiscard]] static Ray ahead_of(const HeadPose& head);

    wire::Vec3 origin;
    /// 1 metre long.
    wire::Vec3 direction;

    /// How far from the eyes it begins, along it.
    [[nodiscard]] float metres_ahead_of(const HeadPose& head) const;
    /// The same line from where it passes the eyes. A headset reports some that begin far behind
    /// what the player looked at.
    [[nodiscard]] Ray from_eyes(const HeadPose& head) const;
};

}  // namespace vw::client
