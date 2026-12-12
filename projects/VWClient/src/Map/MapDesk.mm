#include <VWClient/Map/MapDesk.hpp>

#include <VWClient/Map/MapSettings.hpp>

#include <span>

namespace vw::client {

void MapDesk::update(const std::optional<RoundTarget>& small,
                     const std::optional<RoundTarget>& menu, float seconds) {
    const auto neighbours = menu ? std::span{&*menu, 1} : std::span<const RoundTarget>{};
    script_.advance(seconds, small);
    if (button_.update(hands_.claims(), small, seconds, neighbours) != RoundButton::Press::None) {
        MapSettings::set_folded(!MapSettings::is_folded());
    }
}

}  // namespace vw::client
