#pragma once

#include <VWClient/Input/HandReader.hpp>
#include <VWClient/Map/LargeMapMoment.hpp>
#include <VWClient/Menu/HoldRing.hpp>
#include <VWClient/Net/WorldConnection.hpp>
#include <VWClientCore/Hud/RoundButton.hpp>
#include <VWClientCore/Map/HeldPlace.hpp>
#include <VWClientCore/Map/LargeMap.hpp>
#include <VWClientCore/Options/OptionList.hpp>
#include <VWClientCore/Ownership/KnownLand.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// Does what the player's pinches ask of both maps, keeps the place that they marked, and
/// has the server tell how the land on the large map looks.
class MapDesk {
public:
    struct Player {
        /// In their room.
        HeadPose head;
        /// In the world, as is the direction they face.
        wire::WorldPosition here;
        float yaw;
    };

    /// All must outlive this. Adds what can be done with a place on a map to `options`.
    /// The large map `comes_along` with the player's head in a headset.
    MapDesk(HandReader& hands, WorldConnection& connection, OptionList& options, bool comes_along);

    /// Call once a frame, before anyone else reads the pinches. `small` is the small map or
    /// its button while there is one, and `buttons` are other round ones near it.
    void update(const std::optional<RoundTarget>& small,
                std::span<const std::optional<RoundTarget>> buttons, const Player& player,
                float seconds);

    /// For one frame. Takes the land that arrived since the last call.
    [[nodiscard]] LargeMapMoment moment() {
        return {map_,  connection_.take_overview(), connection_.take_city_map(),
                mark_, *own_land_,                  own_land_version_};
    }

    /// Fills while a pinch on one of the maps becomes a long one.
    [[nodiscard]] HoldRing ring() const;

    /// The place on a map that the player held, once.
    [[nodiscard]] std::optional<HeldPlace> take_held();

    [[nodiscard]] const LargeMap& large_map() const { return map_; }
    /// In front of where the player was at the last update().
    void open_large_map() { open_large_map(player_.here); }
    /// With `middle` in its middle.
    void open_large_map(const wire::WorldPosition& middle) { map_.open(player_.head, middle); }

    /// What they marked.
    [[nodiscard]] const std::optional<wire::WorldPosition>& mark() const { return mark_; }
    /// Of the player and their groups.
    [[nodiscard]] const std::vector<land::OwnArea>& own_land() const { return *own_land_; }

    /// Both maps show it, also after the next launch. Empty takes it away.
    void set_mark(const std::optional<wire::WorldPosition>& place);

private:
    void update_small(const std::optional<RoundTarget>& small,
                      std::span<const std::optional<RoundTarget>> buttons, float seconds);

    HandReader& hands_;
    WorldConnection& connection_;
    RoundButton button_;
    LargeMap map_;
    bool comes_along_;
    Player player_{};
    std::optional<wire::WorldPosition> mark_;
    /// What the pinch on the small map began on.
    std::optional<HeldPlace> pressed_;
    std::optional<HeldPlace> held_;
    bool was_open_ = false;
    KnownLand::Areas own_land_ = std::make_shared<const std::vector<land::OwnArea>>();
    std::uint32_t own_land_version_ = 0;
};

}  // namespace vw::client
