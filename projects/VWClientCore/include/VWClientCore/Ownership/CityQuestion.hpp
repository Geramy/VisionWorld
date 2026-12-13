#pragma once

#include <VWSchemas/common/Space_generated.h>

#include <cstdint>

namespace vw::client {

/// Asks for all cities whose middles lie so near to a place.
struct CityQuestion {
    wire::WorldPosition around;
    /// At most land::CityUses::kMostMetres.
    std::uint32_t metres = 0;
};

}  // namespace vw::client
