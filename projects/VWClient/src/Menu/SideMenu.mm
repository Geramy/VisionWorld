#include <VWClient/Menu/SideMenu.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWClient/Map/MapSettings.hpp>
#include <VWClient/Waypoints/WaypointSettings.hpp>
#include <VWVoice/Codec/Loudness.hpp>

#include <format>

namespace vw::client {
namespace {

std::string_view words_for(RoundButton::Ignored why) {
    switch (why) {
        case RoundButton::Ignored::HandMoved:
            return "the hand moved away";
        case RoundButton::Ignored::HandWalks:
            return "the hand that walks held on, and walks";
        case RoundButton::Ignored::ButtonWentAway:
            return "the button went away";
        case RoundButton::Ignored::No:
            break;
    }
    return "";
}

}  // namespace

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
    if (is_bar && selected_) {
        bar_.stay_open();
    }
    const auto pressed = is_bar ? bar_.update(hands_.claims(), {places, map, head}, seconds)
                                : row_.update(hands_.claims(), places, map, seconds);
    if (was_open && !bar_.is_open()) {
        lose_controller();
    }
    if (was_open != bar_.is_open()) {
        StartupLog::write(was_open ? "The bar of the menu closes" : "The bar of the menu opens");
    }
    if (const auto missed = is_bar ? bar_.missed() : row_.missed()) {
        StartupLog::write(std::format("The button {} did nothing: {}", name_of(missed->number), words_for(missed->why)));
    }
    if (pressed) {
        press(*pressed);
    }
    update_looks();
    update_microphone();
}

void SideMenu::controller(VWControllerWorldCommand command, std::span<const ButtonGroup::Place> places) {
    if (command == VWControllerWorldCommandBack) {
        lose_controller();
        bar_.fold();
        return;
    }
    if (!selected_) {
        if (command == VWControllerWorldCommandToolbar && !places.empty() && places.front()) {
            selected_ = 0;
            if (form_ == SideButtons::Form::Bar) {
                bar_.stay_open();
            }
        }
        return;
    }
    if (command == VWControllerWorldCommandAccept) {
        if (*selected_ < places.size() && places[*selected_]) {
            const auto selected = *selected_;
            if (form_ == SideButtons::Form::Bar && selected == 0) {
                bar_.fold();
            } else {
                press(selected);
                if (form_ == SideButtons::Form::Bar && selected < shown_.size() &&
                    !SideButtons::kAll[shown_[selected].number].is_switch) {
                    bar_.fold();
                }
            }
            if (form_ == SideButtons::Form::Bar && bar_.is_open()) {
                return;
            }
            lose_controller();
        }
        return;
    }
    const bool left = command == VWControllerWorldCommandLeft;
    if (left || command == VWControllerWorldCommandRight) {
        auto next = static_cast<std::ptrdiff_t>(*selected_) + (left ? -1 : 1);
        while (next >= 0 && static_cast<std::size_t>(next) < places.size()) {
            if (const auto index = static_cast<std::size_t>(next); places[index]) {
                selected_ = index;
                break;
            }
            next += left ? -1 : 1;
        }
    }
    if (form_ == SideButtons::Form::Bar) {
        bar_.stay_open();
    }
}

void SideMenu::press(std::size_t number) {
    if (number == shown_.size()) {
        StartupLog::write("Pressed the button microphone");
        menu_.voice->was_pressed = true;
    } else {
        press(shown_[number]);
        if (form_ == SideButtons::Form::Bar && SideButtons::kAll[shown_[number].number].is_switch) {
            bar_.stay_open();
        }
    }
}

std::string_view SideMenu::name_of(std::size_t number) const {
    return number < shown_.size() ? SideButtons::kAll[shown_[number].number].name : "microphone";
}

void SideMenu::press(const SideButtons::Shown& button) {
    StartupLog::write(std::format("Pressed the button {}", SideButtons::kAll[button.number].name));
    if (button.page == SideButtons::kMap) {
        MapSettings::set_folded(!MapSettings::is_folded());
    } else if (button.page == SideButtons::kWaypoints) {
        WaypointSettings::set_shown(!WaypointSettings::are_shown());
    } else {
        menu_.on_asked(button.page);
    }
}

void SideMenu::update_looks() {
    const bool is_bar = form_ == SideButtons::Form::Bar;
    std::uint32_t waiting = 0;
    for (std::size_t i = 0; i < looks_.size(); ++i) {
        looks_[i].pressed = selected_ == i ? 1.0F : (is_bar ? bar_.pressed(i) : row_.pressed(i));
        looks_[i].count = menu_.counts.of(shown_[i].page);
        waiting += looks_[i].count;
        looks_[i].is_on = (shown_[i].page == SideButtons::kMap && !MapSettings::is_folded()) ||
                          (shown_[i].page == SideButtons::kWaypoints && WaypointSettings::are_shown());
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
    const bool is_on = menu_.voice->is_microphone_on;
    if (is_on != microphone_.is_on) {
        StartupLog::write(is_on ? "The microphone is on" : "The microphone is off");
    }
    microphone_ = {.is_on = is_on,
                   .is_coming = menu_.voice->is_microphone_coming,
                   .level = voice::shown_level(menu_.voice->loudness),
                   .pressed = selected_ == number ? 1.0F : (is_bar ? bar_.pressed(number) : row_.pressed(number)),
                   .out = is_bar ? bar_.out() : 1.0F};
}

}  // namespace vw::client
