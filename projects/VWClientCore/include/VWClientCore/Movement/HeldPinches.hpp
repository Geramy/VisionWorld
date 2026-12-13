#pragma once

#include <VWClientCore/Movement/Ray.hpp>

#include <cstdint>
#include <optional>

namespace vw::client {

enum class Hand : std::uint8_t { Unknown, Left, Right };

/// What a pinch is for: one hand moves the player, and the other clicks like a mouse.
enum class PinchUse : std::uint8_t {
    /// For those who play with one hand.
    Either,
    Moves,
    Clicks,
};

/// A hand that pinches, in metres in the player's room, with y up.
struct Pinch {
    /// Differs from one pinch to the next.
    std::uint32_t number = 0;
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
    /// What the player looked at when the pinch began, if the system told. It begins at the eyes.
    std::optional<Ray> ray{};
    /// Where it began as the system told it, in metres ahead of the eyes.
    float ray_began_ahead = 0.0F;
    /// What the system says about it now. Nobody knows yet whether that follows the eyes.
    std::optional<Ray> ray_now{};
    /// The name of the GazeAreas one that lit up under their eyes then, and 0 without one.
    std::uint64_t area = 0;
    /// Stays the same until it ends.
    PinchUse use = PinchUse::Either;
    Hand hand = Hand::Unknown;
};

/// What both hands do at one moment.
struct HeldPinches {
    std::optional<Pinch> walking;
    std::optional<Pinch> other;

    /// Those that may walk, and those that may click, hold and drag.
    [[nodiscard]] HeldPinches moving() const { return without(PinchUse::Clicks); }
    [[nodiscard]] HeldPinches clicking() const { return without(PinchUse::Moves); }
    /// With all rays from the eyes, as a system may let them begin anywhere.
    [[nodiscard]] HeldPinches from_eyes(const HeadPose& head) const;

private:
    [[nodiscard]] HeldPinches without(PinchUse use) const {
        const auto kept = [&](const std::optional<Pinch>& pinch) {
            return pinch && pinch->use != use ? pinch : std::nullopt;
        };
        return {.walking = kept(walking), .other = kept(other)};
    }
};

}  // namespace vw::client
