#pragma once

#include <VWShared/Core/TickClock.hpp>

#include <optional>

namespace vw::server {

/// Whether a player stands or is in the air, and since when.
struct Footing {
    /// Of the ground where they last stood, in metres.
    float ground_metres = 0.0F;
    /// Empty while they stand.
    std::optional<TimePoint> left_ground_at;
};

}  // namespace vw::server
