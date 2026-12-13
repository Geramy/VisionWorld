#include <VWClientCore/Options/TravelOptions.hpp>

namespace vw::client {

void TravelOptions::add(OptionList& options, const std::function<void(const Target&)>& go) {
    const auto is_far = [](const Target& target) { return target.metres_away >= kNearestMetres; };
    for (const auto ability : {Ability::Ground, Ability::Map}) {
        options.add(ability, {.id = "jump-here",
                              .name = "Jump here",
                              .symbol = "arrow.turn.right.down",
                              .applies =
                                  [is_far](const Target& target) {
                                      return target.can_stand && is_far(target);
                                  },
                              .act = go});
    }
    options.add(Ability::Person, {.id = "go-to",
                                  .name = "Go to",
                                  .symbol = "figure.walk.arrival",
                                  .applies = is_far,
                                  .act = go});
    options.add(Ability::Waypoint, {.id = "go-there",
                                    .name = "Go there",
                                    .symbol = "figure.walk.arrival",
                                    .applies = is_far,
                                    .act = go});
}

}  // namespace vw::client
