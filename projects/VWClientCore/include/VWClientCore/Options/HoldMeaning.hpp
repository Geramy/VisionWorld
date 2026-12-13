#pragma once

#include <VWClientCore/Movement/HeldPinches.hpp>
#include <VWClientCore/Options/Target.hpp>

#include <cstdint>

namespace vw::client {

/// What somebody wants who pinches a thing and holds still.
enum class HoldMeaning : std::uint8_t {
    /// To see what they can do with it.
    Options,
    /// To walk there.
    Walk,
};

/// How far things can be, at most, for the hold of a pinch that may do both to open options.
inline constexpr float kNearPersonMetres = 4.0F;
inline constexpr float kNearGroundMetres = 6.0F;

/// `metres` is level, from the feet. Nothing, such as the sky, is a way to walk.
[[nodiscard]] HoldMeaning meaning_of_hold(PinchUse use, const Target& target, float metres);

}  // namespace vw::client
