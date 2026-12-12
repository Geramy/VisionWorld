#pragma once

#include <cstdint>
#include <optional>

namespace vw::client {

/// A hand that pinches, in metres in the player's room.
struct Pinch {
    /// Differs from one pinch to the next.
    std::uint32_t number = 0;
    float x = 0.0F;
    float z = 0.0F;
};

/// What both hands do at one moment.
struct HeldPinches {
    std::optional<Pinch> walking;
    std::optional<Pinch> turning;
};

}  // namespace vw::client
