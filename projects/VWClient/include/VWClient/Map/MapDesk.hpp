#pragma once

#include <VWClient/Debug/ScriptedMap.hpp>
#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Map/LargeMapMoment.hpp>
#include <VWClient/Menu/HoldRing.hpp>
#include <VWClient/Net/WorldConnection.hpp>
#include <VWClientCore/Hud/RoundButton.hpp>
#include <VWClientCore/Map/LargeMap.hpp>

#include <optional>

namespace vw::client {

/// Does what the player's pinches ask of both maps, and has the server tell how the land
/// on the large one looks.
class MapDesk {
public:
    /// Both must outlive this.
    MapDesk(HandReader& hands, WorldConnection& connection)
        : hands_(hands), connection_(connection), script_(hands) {}

    /// Call once a frame, before anyone else reads the pinches. `small` is the small map or
    /// its button while there is one, and `menu` the menu's button next to it. `here` is
    /// where the player is in the world.
    void update(const std::optional<RoundTarget>& small, const std::optional<RoundTarget>& menu,
                const HeadPose& head, const wire::WorldPosition& here, float seconds);

    /// For one frame. Takes the land that arrived since the last call.
    [[nodiscard]] LargeMapMoment moment() { return {map_, connection_.take_overview()}; }

    /// Fills while a pinch on one of the maps becomes a long one.
    [[nodiscard]] HoldRing ring() const;

    /// The place that the player pinched for long, once.
    [[nodiscard]] std::optional<wire::WorldPosition> take_asked_place() {
        return map_.take_asked_place();
    }

private:
    HandReader& hands_;
    WorldConnection& connection_;
    RoundButton button_;
    LargeMap map_;
    ScriptedMap script_;
    bool was_open_ = false;
};

}  // namespace vw::client
