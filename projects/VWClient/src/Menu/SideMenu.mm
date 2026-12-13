#include <VWClient/Menu/SideMenu.hpp>

#include <VWVoice/Codec/Loudness.hpp>

namespace vw::client {

SideMenu::SideMenu(HandReader& hands, const MenuLink& menu)
    : hands_(hands),
      menu_(menu),
      shown_(SideButtons::with(menu.pages)),
      buttons_(shown_.size() + 1) {
    for (const auto& shown : shown_) {
        const auto& button = SideButtons::kAll[shown.number];
        looks_.push_back({.name = button.name, .symbol = button.symbol});
    }
}

void SideMenu::update(std::span<const ButtonGroup::Place> places, const ButtonGroup::Place& map,
                      float seconds) {
    if (const auto pinched = buttons_.update(hands_.claims(), places, map, seconds)) {
        if (*pinched < shown_.size()) {
            menu_.on_asked(shown_[*pinched].page);
        } else {
            menu_.voice->was_pressed = true;
        }
    }
    for (std::size_t i = 0; i < looks_.size(); ++i) {
        looks_[i].pressed = buttons_.pressed(i);
        looks_[i].count = menu_.counts.of(shown_[i].page);
    }
    microphone_ = {.is_on = menu_.voice->is_microphone_on,
                   .level = voice::shown_level(menu_.voice->loudness),
                   .pressed = buttons_.pressed(shown_.size())};
}

}  // namespace vw::client
