#include <VWShared/Hud/HudPoints.hpp>

#include <algorithm>

namespace vw {

std::optional<HudPoint> HudPoints::named(std::string_view name) {
    const auto found = std::ranges::find(kNames, name);
    return found == kNames.end() ? std::nullopt
                                 : std::optional{static_cast<HudPoint>(found - kNames.begin())};
}

std::string_view HudPoints::name_of(HudPoint point) {
    return kNames.at(static_cast<std::size_t>(point));
}

}  // namespace vw
