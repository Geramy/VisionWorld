#pragma once

#include <VWSchemas/common/Space_generated.h>

namespace vw::client {

/// Where somebody stands in the world, whatever their app measures from.
struct WorldStance {
    /// Its height does not count: the feet are on the ground.
    wire::WorldPosition place{};
    /// Like that of a PlayerStance.
    float yaw = 0.0F;
    /// How far a jump has the feet above the ground.
    float metres_up = 0.0F;
};

}  // namespace vw::client
