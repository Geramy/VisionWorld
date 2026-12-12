#pragma once

#include <VWClient/Debug/ScriptedMap.hpp>
#include <VWClient/Input/HandReader.hpp>
#include <VWClientCore/Hud/RoundButton.hpp>

#include <optional>

namespace vw::client {

/// Does what the player's pinches ask of the map.
class MapDesk {
public:
    /// `hands` must outlive this.
    explicit MapDesk(HandReader& hands) : hands_(hands), script_(hands) {}

    /// Call once a frame, before anyone else reads the pinches. `small` is the small map
    /// or its button, in the player's room, and empty while it is hidden. `menu` is the
    /// menu's button next to it.
    void update(const std::optional<RoundTarget>& small, const std::optional<RoundTarget>& menu,
                float seconds);

private:
    HandReader& hands_;
    RoundButton button_;
    ScriptedMap script_;
};

}  // namespace vw::client
