#include <VWClient/Menu/SideMenu.hpp>

namespace vw::client {

SideMenu::SideMenu(HandReader& hands, const MenuLink& menu)
    : hands_(hands),
      menu_(menu),
      shown_(SideButtons::with(menu.pages)),
      buttons_(shown_.size()) {
    for (const auto& button : shown_) {
        looks_.push_back({.number = button.number});
    }
}

void SideMenu::update(std::span<const ButtonGroup::Place> places, const ButtonGroup::Place& map,
                      float seconds) {
    if (const auto pinched = buttons_.update(hands_.claims(), places, map, seconds)) {
        menu_.on_asked(shown_[*pinched].page);
    }
    for (std::size_t i = 0; i < looks_.size(); ++i) {
        looks_[i].pressed = buttons_.pressed(i);
        looks_[i].count = menu_.counts.of(shown_[i].page);
    }
}

}  // namespace vw::client
