#pragma once

#include <VWSchemas/common/Space_generated.h>

#include <cstdint>

namespace vw::server {

/// Round land that one of the servers of a world runs, with the air above it.
struct ServerArea {
    /// Its height does not matter.
    wire::WorldPosition middle;
    float radius_metres = 0.0F;
    /// See WorldRules::server_number.
    std::uint16_t server = 0;
};

}  // namespace vw::server
