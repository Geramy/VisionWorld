#include <VWClient/Hud/SideButtonsPass.hpp>

#include <VWClient/App/WatchedSetting.hpp>
#include <VWClientCore/Hud/RestLook.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>

#import <Foundation/Foundation.h>

#include <algorithm>
#include <string>
#include <utility>

namespace vw::client {
namespace {

constexpr auto kRadius = SideButtons::kRadiusMetres;

HudPoint wanted_point() {
    return WatchedSetting::now<[] {
        return [NSUserDefaults.standardUserDefaults boolForKey:@"ButtonsOnRight"] ? HudPoint::Right
                                                                                  : HudPoint::Left;
    }>();
}

}  // namespace

SideButtonsPass::SideButtonsPass(const PipelineFactory& factory, id<MTLDevice> device)
    : drawing_(factory, device) {}

void SideButtonsPass::prepare(PlayerHud& hud, std::span<const ButtonLook> buttons, Shown shown) {
    shown_ = shown;
    drawing_.prepare(buttons);
    hang(hud, buttons, shown == Shown::No);
    if (std::ranges::any_of(buttons, [](const ButtonLook& look) { return look.pressed > 0.0F; })) {
        hud.wake();
    }
    places_.clear();
    std::ranges::transform(buttons, std::back_inserter(places_), [&](const ButtonLook& button) {
        return shown == Shown::Yes ? hud.target_of(button.name, kRadius) : std::nullopt;
    });
}

void SideButtonsPass::hang(PlayerHud& hud, std::span<const ButtonLook> buttons, bool is_hidden) {
    const auto point = is_hidden ? std::nullopt : std::optional{wanted_point()};
    if (std::exchange(point_, point) == point) {
        return;
    }
    int importance = 100;
    for (const auto& button : buttons) {
        if (!point) {
            hud.take_off(button.name);
            continue;
        }
        // Without the first one nobody could open the menu to show the others again.
        hud.put({.name = std::string{button.name},
                 .point = *point,
                 .half_width_metres = kRadius,
                 .half_height_metres = kRadius,
                 .is_in_row = true,
                 .importance = importance--,
                 .always_shown = &button == &buttons.front()});
    }
}

void SideButtonsPass::encode(id<MTLRenderCommandEncoder> encoder, const PlayerHud& hud,
                             std::span<const ButtonLook> buttons) const {
    if (shown_ != Shown::Yes) {
        return;
    }
    std::vector<VWRoundButton> drawn;
    for (std::size_t i = 0; i < buttons.size(); ++i) {
        // News must not go unseen.
        const auto look = RestLook::of(buttons[i].count > 0 ? 1.0F : hud.awake());
        if (const auto button =
                drawing_.button(i, hud.place_of(buttons[i].name), buttons[i].pressed, look)) {
            drawn.push_back(*button);
        }
    }
    drawing_.encode(encoder, drawn);
}

}  // namespace vw::client
