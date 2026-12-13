#pragma once

#include <VWClientCore/Options/OptionList.hpp>

#include <functional>
#include <optional>

namespace vw::client {

/// What can be done with the sign of a waypoint, besides going there.
class WaypointOptions {
public:
    struct Actions {
        /// The sign of this place is the goal from now on. Empty when there is none.
        std::function<void(const std::optional<wire::WorldPosition>&)> set_goal;
        std::function<void(const wire::WorldPosition&)> show_on_map;
        std::function<void(const Waypoint::Id&)> hide;
    };

    static void add(OptionList& options, const Actions& actions);
};

}  // namespace vw::client
