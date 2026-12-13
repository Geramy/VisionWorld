#include <VWClientCore/Options/WaypointOptions.hpp>

namespace vw::client {

void WaypointOptions::add(OptionList& options, const Actions& actions) {
    const auto is_goal = [](const Target& target) { return target.is_marked; };
    const auto is_other = [](const Target& target) { return !target.is_marked; };
    options.add(Ability::Waypoint,
                {.id = "lead-there",
                 .name = "Lead me there",
                 .symbol = "location.north.line",
                 .applies = is_other,
                 .act = [goal = actions.set_goal](const Target& target) { goal(target.place); }});
    options.add(Ability::Waypoint,
                {.id = "lead-no-more",
                 .name = "Stop leading me",
                 .symbol = "location.slash",
                 .applies = is_goal,
                 .act = [goal = actions.set_goal](const Target&) { goal(std::nullopt); }});
    options.add(Ability::Waypoint,
                {.id = "show-on-map",
                 .name = "Show on the map",
                 .symbol = "map",
                 .act = [show = actions.show_on_map](const Target& target) { show(target.place); }});
    options.add(Ability::Waypoint,
                {.id = "hide",
                 .name = "Hide",
                 .symbol = "eye.slash",
                 .applies = is_other,
                 .act = [hide = actions.hide](const Target& target) { hide(target.waypoint); }});
}

}  // namespace vw::client
