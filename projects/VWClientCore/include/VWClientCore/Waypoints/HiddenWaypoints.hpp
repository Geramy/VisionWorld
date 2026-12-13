#pragma once

#include <VWClientCore/Waypoints/Waypoint.hpp>

#include <set>
#include <string>
#include <string_view>

namespace vw::client {

/// Places whose signs the player does not want to see, as the app remembers them.
class HiddenWaypoints {
public:
    HiddenWaypoints() = default;
    /// What text() gave. Whatever else is in there does not count.
    explicit HiddenWaypoints(std::string_view text);

    void add(const Waypoint::Id& id) { ids_.insert(id); }
    [[nodiscard]] bool contains(const Waypoint::Id& id) const { return ids_.contains(id); }
    [[nodiscard]] std::string text() const;

private:
    std::set<Waypoint::Id> ids_;
};

}  // namespace vw::client
