#include <VWClient/Map/MapDesk.hpp>

#include <VWClient/Map/MapSettings.hpp>

namespace vw::client {

void MapDesk::update(const std::optional<RoundTarget>& small, float seconds) {
    script_.advance(seconds, small);
    if (button_.update(hands_.claims(), small, seconds) != RoundButton::Press::None) {
        MapSettings::set_folded(!MapSettings::is_folded());
    }
}

}  // namespace vw::client
