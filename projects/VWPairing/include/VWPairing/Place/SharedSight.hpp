#pragma once

#include <VWPairing/Place/Pose.hpp>

namespace vw::pairing {

/// The same picture on the phone's screen at one moment, as both devices know it.
struct SharedSight {
    /// Found by the glasses' cameras, in the glasses' room.
    Pose seen_by_glasses;
    /// Where the phone had its screen then, in the phone's room.
    Pose known_by_phone;
};

}  // namespace vw::pairing
