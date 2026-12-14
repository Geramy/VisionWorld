#pragma once

#include <VWClient/Land/WorldGround.hpp>
#include <VWClient/Waypoints/ShownWaypoint.hpp>
#include <VWClient/Waypoints/WaypointLink.hpp>
#include <VWClient/Waypoints/WaypointPlaces.hpp>
#include <VWClientCore/Movement/RoomPlacement.hpp>
#include <VWClientCore/Options/OptionList.hpp>
#include <VWClientCore/View/HeadPose.hpp>
#include <VWClientCore/World/Scene.hpp>
#include <VWClientCore/Waypoints/EdgeArrow.hpp>
#include <VWClientCore/Waypoints/HeldWaypoint.hpp>
#include <VWClientCore/Waypoints/WaypointChoice.hpp>
#include <VWClientCore/Waypoints/WaypointPress.hpp>

#include <simd/simd.h>

#include <map>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace vw::client {

/// Keeps the signs that point to the player's land, city, groups and friends, to the start and
/// to the place that they marked.
class WaypointDesk {
public:
    struct Scene {
        /// Where the player's room is seen to stand.
        RoomPlacement room;
        /// In it.
        HeadPose head;
        const client::Scene& world;
        const WorldGround& ground;
        /// Signs are faint behind the options.
        bool has_options = false;

        /// In the drawn world.
        [[nodiscard]] simd_float3 eyes() const {
            const auto at = room.to_world({.x = head.x, .z = head.z, .yaw = head.yaw});
            return {at.x, room.height() + head.y, at.z};
        }
    };

    /// All must outlive this. Adds what can be done with a waypoint to `options`.
    WaypointDesk(WorldConnection& connection, WaypointLink& link, MapDesk& maps, OptionList& options);

    /// Reads pinches on the signs. Call it once a frame, before anyone walks with them.
    void press(PinchClaims& pinches, bool is_menu_open, float seconds);
    /// The one that the player pinched, once.
    [[nodiscard]] std::optional<HeldWaypoint> take_held() { return std::exchange(held_, std::nullopt); }

    /// The visible sign that the controller points to.
    [[nodiscard]] std::optional<HeldWaypoint> at(const Ray& look) const;

    /// Once a frame, after the player has moved.
    void update(const Scene& scene, float seconds);
    /// The furthest first, and one at the edge last. Stays until the next update().
    [[nodiscard]] std::span<const ShownWaypoint> shown() const { return shown_; }

private:
    struct Place {
        Waypoint waypoint;
        float metres = 0.0F;
    };
    /// One sign, with the place that it hangs above and all others that it stands for.
    struct Sign {
        std::vector<Place> places;
        std::shared_ptr<const SignPicture> picture;
        WaypointWords words;
        float seconds_since_asked = 0.0F;
        float opacity = 0.0F;
        /// Glides to the wanted one. See WaypointChoice::Sign.
        float level = 0.0F;
        float wanted_level = 0.0F;
        bool is_wanted = true;
        bool is_behind_land = false;
        /// Whether it tells all its places.
        bool is_open = false;
    };

    [[nodiscard]] std::optional<HeldWaypoint> target(const std::optional<WaypointPress::Line>& line) const;
    void find_places(const Scene& scene);
    void choose_signs(const Scene& scene);
    void take_pictures();
    /// False once it has gone.
    [[nodiscard]] bool follow(Sign& sign, const Scene& scene, float seconds);
    void ask_for_picture(Sign& sign, const ShownWaypoint& shown, float seconds);
    /// What can be pinched of it.
    void add_lines(const Sign& sign, WaypointPress::Sign seen, bool is_goal);

    WaypointPlaces finder_;
    WaypointLink& link_;
    WaypointChoice choice_;
    EdgeArrow arrow_;
    WaypointPlaces::Found found_;
    std::map<Waypoint::Id, Sign> signs_;
    std::vector<ShownWaypoint> shown_;
    std::vector<WaypointPress::Line> lines_;
    WaypointPress press_;
    std::optional<HeldWaypoint> held_;
    float brightness_ = 1.0F;
    float seconds_to_places_ = 0.0F;
    float seconds_to_choice_ = 0.0F;
};

}  // namespace vw::client
