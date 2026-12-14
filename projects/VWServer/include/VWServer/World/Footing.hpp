#pragma once

#include <VWShared/Core/TickClock.hpp>

#include <optional>

namespace vw::server {

/// Whether a player stands or is in the air, and since when.
struct Footing {
    /// Of the ground where they last stood, in metres.
    float ground_metres = 0.0F;
    /// The current arc's start, empty while they stand.
    std::optional<TimePoint> took_off_at{};
    /// Set for the additional arc and cleared only after landing.
    std::optional<float> extra_origin{};
};

}  // namespace vw::server
