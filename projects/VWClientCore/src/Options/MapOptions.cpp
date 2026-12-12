#include <VWClientCore/Options/MapOptions.hpp>

namespace vw::client {

void MapOptions::add(OptionList& options, const Actions& actions) {
    options.add(Ability::Map,
                {.id = "big-map",
                 .name = "Big map",
                 .symbol = "map",
                 .place = OptionPlace::First,
                 .applies = [](const Target& target) { return !target.is_on_large_map; },
                 .act = [open = actions.open_large_map](const Target&) { open(); }});
    options.add(Ability::Map,
                {.id = "mark",
                 .name = "Mark this place",
                 .symbol = "mappin",
                 .applies = [](const Target& target) { return !target.is_marked; },
                 .act = [mark = actions.set_mark](const Target& target) { mark(target.place); }});
    options.add(Ability::Map,
                {.id = "unmark",
                 .name = "Remove the mark",
                 .symbol = "mappin.slash",
                 .applies = [](const Target& target) { return target.is_marked; },
                 .act = [mark = actions.set_mark](const Target&) { mark(std::nullopt); }});
}

}  // namespace vw::client
