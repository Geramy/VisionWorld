#pragma once

#include <VWClientCore/Hud/RoundButton.hpp>
#include <VWClientCore/Waypoints/Waypoint.hpp>
#include <VWClientCore/Waypoints/WaypointStand.hpp>

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// Notices when the player pinches the sign of a waypoint. The pinch is one for a button, so the
/// hand that walks still walks when it holds for longer.
class WaypointPress {
public:
    /// One place on a sign, as a target in the player's room.
    struct Line {
        Waypoint::Id id{};
        RoundTarget spot{};
    };

    /// A sign as the eyes see it. Angles are in radians, and `yaw` is in the player's room.
    struct Sign {
        wire::Vec3 eyes{};
        float yaw = 0.0F;
        /// The middle of its lowest line.
        float pitch = 0.0F;
        float half_line = WaypointStand::kHalfLine;
        float half_width = 0.0F;

        /// Where the line is that has `below` others under it.
        [[nodiscard]] RoundTarget line(std::size_t below) const;
    };

    /// Call it once a frame, before anyone walks with a pinch. The line that was pinched, once.
    [[nodiscard]] std::optional<Line> update(PinchClaims& pinches, std::span<const Line> lines, float seconds);

    /// The same targets for a player using the centre of their view.
    [[nodiscard]] static std::optional<Line> looked_at(const Ray& ray, std::span<const Line> lines);

private:
    [[nodiscard]] static std::optional<Line> looked_at(const PinchClaims& pinches, std::span<const Line> lines);

    RoundButton button_;
    Line pressed_;
};

}  // namespace vw::client
