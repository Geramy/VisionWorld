#include <VWClient/Map/MapDesk.hpp>

#include <VWClient/Map/MapSettings.hpp>
#include <VWClientCore/Options/MapOptions.hpp>

#include <utility>
#include <vector>

namespace vw::client {

MapDesk::MapDesk(HandReader& hands, WorldConnection& connection, OptionList& options,
                 bool comes_along)
    : hands_(hands), connection_(connection), comes_along_(comes_along), mark_(MapSettings::mark()) {
    MapOptions::add(options, {.open_large_map = [this] { open_large_map(); },
                              .set_mark = [this](const auto& place) { set_mark(place); }});
}

void MapDesk::update(const std::optional<RoundTarget>& small,
                     std::span<const std::optional<RoundTarget>> buttons, const Player& player,
                     float seconds) {
    player_ = player;
    held_.reset();
    update_small(small, buttons, seconds);
    map_.update(hands_.claims(), seconds,
                comes_along_ ? std::optional{player.head} : std::nullopt);
    if (const auto spot = map_.take_held_spot()) {
        held_ = HeldPlace::on_large(map_.target(), *spot, *map_.view(), mark_);
    }
    if (std::exchange(was_open_, map_.is_open()) || map_.is_open()) {
        connection_.show_map(map_.view());
    }
    if (const auto* land = connection_.land_link().take_own_land()) {
        own_land_ = *land;
        ++own_land_version_;
    }
}

void MapDesk::update_small(const std::optional<RoundTarget>& small,
                           std::span<const std::optional<RoundTarget>> buttons, float seconds) {
    std::vector<RoundTarget> neighbours;
    for (const auto& button : buttons) {
        if (button) {
            neighbours.push_back(*button);
        }
    }
    switch (button_.update(hands_.claims(), small, seconds, neighbours)) {
        case RoundButton::Press::Quick:
            MapSettings::set_folded(!MapSettings::is_folded());
            break;
        case RoundButton::Press::Long:
            held_ = pressed_;
            break;
        case RoundButton::Press::None:
            break;
    }
    if (!button_.is_pressed()) {
        pressed_.reset();
    } else if (const auto ray = button_.ray(); ray && small && !pressed_) {
        // Now, as the map turns with the head.
        pressed_ = HeldPlace::on_small(*small, *ray, MapSettings::is_folded(), player_.here,
                                       player_.yaw, mark_);
    }
}

std::optional<HeldPlace> MapDesk::take_held() {
    return std::exchange(held_, std::nullopt);
}

void MapDesk::set_mark(const std::optional<wire::WorldPosition>& place) {
    mark_ = place;
    MapSettings::set_mark(place);
}

HoldRing MapDesk::ring() const {
    if (button_.is_pressed()) {
        return {button_.progress(), button_.ray()};
    }
    const auto hold = map_.hold();
    return {HoldStill::progress(hold.seconds), hold.ray, true};
}

}  // namespace vw::client
