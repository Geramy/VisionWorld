#pragma once

#include <VWSchemas/common/Space_generated.h>

namespace vw::client {

/// Where the player looked, in metres in their room.
struct Ray {
    wire::Vec3 origin;
    /// 1 metre long.
    wire::Vec3 direction;
};

}  // namespace vw::client
