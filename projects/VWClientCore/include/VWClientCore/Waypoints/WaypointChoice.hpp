#pragma once

#include <VWClientCore/Waypoints/WaypointSight.hpp>

#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <span>
#include <vector>

namespace vw::client {

/// Picks which of all waypoints get a sign, and how high it hangs. There may be any number of them,
/// but a view full of signs helps nobody. Those in the same direction share one, and one that would
/// cover its neighbour hangs above it. Asking again a little later changes as little as possible, so
/// nothing flickers at a limit.
class WaypointChoice {
public:
    static constexpr std::size_t kMostSigns = 12;
    /// Leaves room for the other kinds.
    static constexpr std::size_t kMostOfKind = 6;
    /// One above the other.
    static constexpr int kLevels = 4;

    struct Sign {
        [[nodiscard]] bool operator==(const Sign&) const = default;

        /// Where it is in `sights`.
        std::size_t sight = 0;
        /// 0 is right above its place.
        int level = 0;
        /// The other places it stands for, the nearest first.
        std::vector<std::size_t> others{};
    };

    /// All around the player, the goal first and then the nearest.
    [[nodiscard]] std::vector<Sign> choose(std::span<const WaypointSight> sights,
                                           const std::optional<Waypoint::Id>& goal);

private:
    struct Known {
        /// Signs show themselves.
        Waypoint::Id shown_by;
        int level = 0;
    };

    /// Those without a place that the player has reached, in the order of choose().
    [[nodiscard]] std::vector<std::size_t> in_order(std::span<const WaypointSight> sights,
                                                    const std::optional<Waypoint::Id>& goal);
    [[nodiscard]] bool is_same_way(const WaypointSight& sign, const WaypointSight& other) const;
    /// The lowest where it covers none of `signs`. Empty when it does on all.
    [[nodiscard]] std::optional<int> free_level(std::span<const Sign> signs, std::span<const WaypointSight> sights,
                                                std::size_t index, const std::optional<Waypoint::Id>& goal) const;

    std::set<Waypoint::Id> reached_;
    std::map<Waypoint::Id, Known> known_;
};

}  // namespace vw::client
