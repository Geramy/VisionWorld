#pragma once

#include <VWClientCore/Map/MapLens.hpp>
#include <VWClientCore/World/AvatarPose.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace vw::client {

/// Something small on top of the land. Sizes are shares of the map's radius.
struct MapMark {
    enum class Kind : std::uint32_t { Person, North, Self, Close, Marked, ZoomIn, ZoomOut, Land };

    MapPoint place;
    float size = 0.0F;
    Kind kind = Kind::Person;
};

/// The marks on a map: other people, north, a place that the player marked, and the player.
class MapMarks {
public:
    struct Settings {
        /// For all marks alike.
        float size = 1.0F;
        /// Where to pinch to close or zoom the map, below its rim, and how large each is.
        std::optional<MapMark> closing_mark{};
        std::optional<MapMark> zoom_in_mark{};
        std::optional<MapMark> zoom_out_mark{};
    };

    /// All marks together stay below what Metal takes without a buffer, 4 kB.
    static constexpr std::size_t kMaxPeople = 190;
    static constexpr std::size_t kMaxWaypoints = 48;
    /// People and distant lands further away than the map shows stand here, so one knows the way
    /// to them.
    static constexpr float kRim = 0.92F;

    static constexpr float kPersonSize = 0.05F;
    static constexpr float kDistantSize = 0.03F;
    static constexpr float kLandSize = 0.085F;
    static constexpr float kDistantLandSize = 0.055F;
    static constexpr float kNorthSize = 0.1F;
    static constexpr float kSelfSize = 0.12F;
    static constexpr float kMarkedSize = 0.11F;

    MapMarks() = default;
    explicit MapMarks(const Settings& settings) : settings_(settings) {}

    /// In the order to draw them, the player on top. `self` is where the player stands,
    /// `marked` the place that they marked, and `waypoints` far lands or destinations.
    [[nodiscard]] std::span<const MapMark> place(const MapLens& lens, const MapLens::Place& self,
                                                 std::span<const AvatarPose> people,
                                                 const std::optional<MapLens::Place>& marked = {},
                                                 std::span<const MapLens::Place> waypoints = {});

private:
    Settings settings_;
    std::vector<MapMark> marks_;
};

}  // namespace vw::client
