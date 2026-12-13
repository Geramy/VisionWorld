#pragma once

#include <VWClientCore/Hud/HudSpots.hpp>

#include <optional>

namespace vw::client {

/// Shows at the edge of the view which way to turn to see a goal. Angles are in radians from the
/// middle of the view, to the left and upwards.
class EdgeArrow {
public:
    /// Where it lies, inside what both eyes see and below the upper part of the view.
    static constexpr float kSide = 24 * HudSpots::kDegree;
    static constexpr float kTop = 6 * HudSpots::kDegree;
    static constexpr float kBottom = -14 * HudSpots::kDegree;

    struct Look {
        float yaw = 0.0F;
        float pitch = 0.0F;
        /// Which way it points: 0 to the right, and a quarter of a turn is up.
        float turn = 0.0F;
    };

    /// Empty while the goal itself is in the view.
    [[nodiscard]] std::optional<Look> update(float yaw, float pitch);

private:
    /// Whether it lies on the left. Empty while there is none.
    std::optional<bool> is_left_;
};

}  // namespace vw::client
