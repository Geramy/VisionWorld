#pragma once

#include <VWClientCore/Map/MapView.hpp>
#include <VWClientCore/View/RoundTarget.hpp>

#include <optional>

namespace vw::client {

/// A place on one of the maps that the player looked at and held, to see what they can
/// do there.
struct HeldPlace {
    /// How near the mark counts as the mark itself, in radii of the map.
    static constexpr float kMarkReach = 0.08F;

    using Mark = std::optional<wire::WorldPosition>;

    /// On the small map, around a player who stands at `here` and faces `yaw` in the world.
    /// Folded to a button it stands for the player's own place.
    [[nodiscard]] static HeldPlace on_small(const RoundTarget& map, const Ray& look, bool is_folded,
                                            const wire::WorldPosition& here, float yaw,
                                            const Mark& mark);

    [[nodiscard]] static HeldPlace on_large(const RoundTarget& map, const MapPoint& spot,
                                            const MapView& view, const Mark& mark);

    wire::WorldPosition place;
    /// The map in the player's room, and where on it the place is.
    RoundTarget map;
    MapPoint spot;
    bool is_on_large_map = false;
    /// Whether that is the place that the player marked.
    bool is_on_mark = false;
};

}  // namespace vw::client
