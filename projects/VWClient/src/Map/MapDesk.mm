#include <VWClient/Map/MapDesk.hpp>

#include <VWClient/Map/MapSettings.hpp>

#include <span>
#include <utility>

namespace vw::client {

void MapDesk::update(const std::optional<RoundTarget>& small,
                     const std::optional<RoundTarget>& menu, const HeadPose& head,
                     const wire::WorldPosition& here, float seconds) {
    const auto neighbours = menu ? std::span{&*menu, 1} : std::span<const RoundTarget>{};
    script_.advance(seconds, small, map_, head);
    switch (button_.update(hands_.claims(), small, seconds, neighbours)) {
        case RoundButton::Press::Quick:
            MapSettings::set_folded(!MapSettings::is_folded());
            break;
        case RoundButton::Press::Long:
            map_.open(head, here);
            break;
        case RoundButton::Press::None:
            break;
    }
    map_.update(hands_.claims(), seconds);
    if (std::exchange(was_open_, map_.is_open()) || map_.is_open()) {
        connection_.show_map(map_.view());
    }
}

HoldRing MapDesk::ring() const {
    if (button_.is_pressed()) {
        return {button_.progress(), button_.ray()};
    }
    const auto hold = map_.hold();
    return {HoldToOpen::progress(hold.seconds), hold.ray};
}

}  // namespace vw::client
