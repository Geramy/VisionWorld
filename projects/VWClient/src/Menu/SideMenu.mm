#include <VWClient/Menu/SideMenu.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Map/MapSettings.hpp>
#include <VWVoice/Codec/Loudness.hpp>

#include <format>

namespace vw::client {

SideMenu::SideMenu(HandReader& hands, const MenuLink& menu, SideButtons::Form form)
    : hands_(hands),
      menu_(menu),
      form_(form),
      shown_(SideButtons::with(menu.pages, form)),
      row_(shown_.size() + 1),
      bar_(shown_.size() - 1, 1) {
    for (const auto& shown : shown_) {
        const auto& button = SideButtons::kAll[shown.number];
        looks_.push_back({.name = button.name, .symbol = button.symbol, .title = button.title});
    }
    update_looks();
}

void SideMenu::update(std::span<const ButtonGroup::Place> places, const ButtonGroup::Place& map,
                      const HeadPose& head, float seconds) {
    menu_.head->publish(head);
    const bool is_bar = form_ == SideButtons::Form::Bar;
    const auto was_open = bar_.is_open();
    const auto pressed = is_bar ? bar_.update(hands_.claims(), {places, map, head}, seconds)
                                : row_.update(hands_.claims(), places, map, seconds);
    if (was_open != bar_.is_open()) {
        StartupLog::write(was_open ? "The bar of the menu closes" : "The bar of the menu opens");
    }
    if (pressed == shown_.size()) {
        menu_.voice->was_pressed = true;
    } else if (pressed) {
        press(shown_[*pressed]);
        if (is_bar && SideButtons::kAll[shown_[*pressed].number].is_switch) {
            bar_.stay_open();
        }
    }
    update_looks();
    update_microphone();
}

void SideMenu::press(const SideButtons::Shown& button) {
    StartupLog::write(std::format("Pressed the button {}", SideButtons::kAll[button.number].name));
    if (button.page == SideButtons::kMap) {
        MapSettings::set_folded(!MapSettings::is_folded());
    } else {
        menu_.on_asked(button.page);
    }
}

void SideMenu::update_looks() {
    const bool is_bar = form_ == SideButtons::Form::Bar;
    std::uint32_t waiting = 0;
    for (std::size_t i = 0; i < looks_.size(); ++i) {
        looks_[i].pressed = is_bar ? bar_.pressed(i) : row_.pressed(i);
        looks_[i].count = menu_.counts.of(shown_[i].page);
        waiting += looks_[i].count;
        looks_[i].is_on = shown_[i].page == SideButtons::kMap && !MapSettings::is_folded();
        looks_[i].out = is_bar && i > 0 ? bar_.out() : 1.0F;
    }
    if (is_bar) {
        // What nobody sees while the others are away.
        looks_.front().is_arrow = bar_.is_open();
        looks_.front().count = bar_.is_open() ? 0 : waiting;
    }
}

void SideMenu::update_microphone() {
    const bool is_bar = form_ == SideButtons::Form::Bar;
    const auto number = shown_.size();
    microphone_ = {.is_on = menu_.voice->is_microphone_on,
                   .level = voice::shown_level(menu_.voice->loudness),
                   .pressed = is_bar ? bar_.pressed(number) : row_.pressed(number),
                   .out = is_bar ? bar_.out() : 1.0F};
}

}  // namespace vw::client
