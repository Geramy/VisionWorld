#pragma once

#include <VWClientCore/Movement/PinchClaims.hpp>
#include <VWClientCore/View/RoundTarget.hpp>

#include <cstdint>
#include <optional>
#include <span>

namespace vw::client {

/// Something round in the view that the player can pinch. Who looks at it as the pinch
/// begins means it, and neither walks nor opens the menu with that pinch.
class RoundButton {
public:
    enum class Press {
        None,
        Quick,
        /// Comes while the hand still holds.
        Long
    };

    /// Why a pinch that it took did nothing.
    enum class Ignored { No, HandMoved, HandWalks, ButtonWentAway };

    /// The hand that walks presses it only so briefly. Held for longer, it walks: people look
    /// at the ground a few metres ahead, and that is where buttons hang.
    static constexpr float kWalkersSeconds = 0.3F;

    /// Call once a frame, before anyone else reads the pinches. `place` is in the player's
    /// room, like the pinches, and empty while there is nothing to pinch.
    /// A look between it and one of `others` means the nearer one.
    [[nodiscard]] Press update(PinchClaims& pinches, const std::optional<RoundTarget>& place,
                               float seconds, std::span<const RoundTarget> others = {});

    /// About the last update().
    [[nodiscard]] Ignored ignored() const { return ignored_; }

    /// Whether a pinch is on it that can still do something.
    [[nodiscard]] bool is_pressed() const { return pinch_.has_value(); }
    /// How near a long pinch is, from 0 to 1. A quick one stays at 0.
    [[nodiscard]] float progress() const;
    /// Where the player looked when the pinch began.
    [[nodiscard]] std::optional<Ray> ray() const {
        return pinch_ ? pinch_->ray : std::nullopt;
    }

private:
    void look_for_new(PinchClaims& pinches, const RoundTarget& place,
                      std::span<const RoundTarget> others);
    void skip_old(const HeldPinches& held);

    /// As it began.
    std::optional<Pinch> pinch_;
    float held_seconds_ = 0.0F;
    Ignored ignored_ = Ignored::No;
    /// The highest pinch number seen, as they count up.
    std::uint32_t newest_ = 0;
};

}  // namespace vw::client
