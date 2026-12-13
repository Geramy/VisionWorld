#pragma once

#include <VWClientCore/Movement/Ray.hpp>

#include <cstdint>
#include <optional>

namespace vw::client {

/// A hand that pinches, in metres in the player's room, with y up.
struct Pinch {
    /// Differs from one pinch to the next.
    std::uint32_t number = 0;
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
    /// What the player looked at when the pinch began, if the system told.
    std::optional<Ray> ray{};
    /// What the system says about it now. Nobody knows yet whether that follows the eyes.
    std::optional<Ray> ray_now{};
};

/// What both hands do at one moment.
struct HeldPinches {
    std::optional<Pinch> walking;
    std::optional<Pinch> other;
};

}  // namespace vw::client
