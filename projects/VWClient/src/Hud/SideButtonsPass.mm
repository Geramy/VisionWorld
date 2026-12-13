#include <VWClient/Hud/SideButtonsPass.hpp>

#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/Hud/RestLook.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace vw::client {
namespace {

constexpr auto kRadius = SideButtons::kRadiusMetres;

}  // namespace

SideButtonsPass::SideButtonsPass(const PipelineFactory& factory, id<MTLDevice> device)
    : drawing_(factory, device), strip_(factory) {}

void SideButtonsPass::prepare(PlayerHud& hud, std::span<const ButtonLook> buttons, Shown shown) {
    shown_ = shown;
    const bool is_bar = hud.layout().has_menu_bar();
    drawing_.prepare(buttons, is_bar);
    hang(hud, buttons, shown != Shown::No);
    if (std::ranges::any_of(buttons, [](const ButtonLook& look) { return look.pressed > 0.0F || look.is_arrow; })) {
        hud.wake();
    }
    if (is_bar && !buttons.empty()) {
        hud.hold_near(buttons.front().name, buttons.front().is_arrow);
    }
    places_.clear();
    for (const auto& button : buttons) {
        places_.push_back(shown == Shown::Yes && button.out >= 1.0F
                              ? hud.target_of(button.name, kRadius)
                              : std::nullopt);
    }
}

void SideButtonsPass::hang(PlayerHud& hud, std::span<const ButtonLook> buttons, bool is_hung) {
    const bool is_bar = hud.layout().has_menu_bar();
    const auto was_bar = std::exchange(was_bar_, is_bar);
    if (std::exchange(is_hung_, is_hung) == is_hung && was_bar == is_bar) {
        return;
    }
    int number = 0;
    for (const auto& button : buttons) {
        if (!is_hung) {
            hud.take_off(button.name);
            continue;
        }
        const bool is_first = &button == &buttons.front();
        // Without the first one nobody could open the menu to show the others again.
        hud.put({.name = std::string{button.name},
                 .point = HudPoint::Left,
                 .half_width_metres = kRadius,
                 .half_height_metres = kRadius,
                 .is_in_row = true,
                 .half_row_metres = is_bar ? SideButtons::kHalfSlotMetres : 0.0F,
                 .importance = (is_bar && !is_first ? 80 : 100) - number++,
                 .always_shown = is_first});
    }
}

std::optional<ViewPlace> SideButtonsPass::place_of(const PlayerHud& hud, std::span<const ButtonLook> buttons,
                                                   std::size_t number) const {
    const auto place = hud.place_of(buttons[number].name);
    if (!place || buttons[number].out >= 1.0F) {
        return place;
    }
    const auto first = hud.place_of(buttons.front().name);
    return first && buttons[number].out > 0.0F ? std::optional{first->towards(*place, buttons[number].out)}
                                               : std::nullopt;
}

void SideButtonsPass::encode_strip(id<MTLRenderCommandEncoder> encoder, const PlayerHud& hud,
                                   std::span<const ButtonLook> buttons) const {
    const auto out = buttons.empty() ? 0.0F : buttons.back().out;
    if (!hud.layout().has_menu_bar() || out <= 0.0F) {
        return;
    }
    std::optional<ViewPlace> last;
    for (std::size_t i = buttons.size() - 1; i > 0 && !last; --i) {
        last = place_of(hud, buttons, i);
    }
    if (const auto first = place_of(hud, buttons, 0); first && last) {
        strip_.encode(encoder, *first, *last, kRadius, out);
    }
}

void SideButtonsPass::encode(id<MTLRenderCommandEncoder> encoder, const PlayerHud& hud,
                             std::span<const ButtonLook> buttons) const {
    if (shown_ != Shown::Yes) {
        return;
    }
    encode_strip(encoder, hud, buttons);
    std::vector<VWRoundButton> drawn;
    // The first one last, as the others come out from below it.
    for (auto i = buttons.size(); i-- > 0;) {
        // News must not go unseen.
        const auto rest = RestLook::of(buttons[i].count > 0 ? 1.0F : hud.awake());
        if (const auto button = drawing_.button(i, place_of(hud, buttons, i), buttons[i], rest)) {
            drawn.push_back(*button);
        }
    }
    drawing_.encode(encoder, drawn);
}

}  // namespace vw::client
