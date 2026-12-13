#pragma once

#include <VWClientCore/Hud/EyeWindow.hpp>
#include <VWClientCore/Hud/HudSpots.hpp>

#include <span>

namespace vw::client {

/// How far out things may be in the player's view, in radians from its middle.
struct HudFrame {
    /// Where things at the sides and in the corners end.
    float side = kUsualSide;
    float top = 24 * HudSpots::kDegree;
    float bottom = -34.5F * HudSpots::kDegree;

    /// Far enough out to leave the middle 20 degrees to each side free, the map included.
    static constexpr float kUsualSide = 33 * HudSpots::kDegree;
    static constexpr float kNearestSide = 22 * HudSpots::kDegree;
    static constexpr float kFarthestSide = 40 * HudSpots::kDegree;

    /// The player wishes things to end at `side`. They end earlier where not all eyes would
    /// see them whole.
    [[nodiscard]] static HudFrame within(std::span<const EyeWindow> eyes, float side);

    /// How far down things near the middle may end so that all eyes see them whole, with 2
    /// degrees to spare. Negative, as upwards counts.
    [[nodiscard]] static float lowest(std::span<const EyeWindow> eyes);

    [[nodiscard]] bool operator==(const HudFrame&) const = default;
};

}  // namespace vw::client
