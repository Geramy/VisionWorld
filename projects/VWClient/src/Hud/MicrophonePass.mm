#include <VWClient/Hud/MicrophonePass.hpp>

#include <VWClientCore/Hud/RestLook.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <utility>

namespace vw::client {
namespace {

constexpr std::string_view kName = "microphone";
constexpr std::string_view kTitle = "Microphone";
/// Off and on, and the same with its name.
constexpr std::array kPictures{
    ButtonLook{.name = kName, .symbol = "mic.slash.fill"},
    ButtonLook{.name = kName, .symbol = "mic.fill"},
    ButtonLook{.name = kName, .symbol = "mic.slash.fill", .title = kTitle},
    ButtonLook{.name = kName, .symbol = "mic.fill", .title = kTitle}};
constexpr simd_float4 kGreen{0.02F, 0.27F, 0.09F, 0.92F};
constexpr simd_float4 kAmber{0.38F, 0.18F, 0.01F, 0.92F};
/// Beside a folded bar, 1.9 degrees across.
constexpr float kSmall = 0.63F;
/// So that on looks different from off even in silence.
constexpr float kLowestLevel = 0.12F;

}  // namespace

MicrophonePass::MicrophonePass(const PipelineFactory& factory, id<MTLDevice> device)
    : drawing_(factory, device) {}

MicrophonePass::Wish MicrophonePass::wish(const PlayerHud& hud, const MicrophoneLook& look) {
    const bool is_in_row = hud.layout().has_microphone_in_row;
    return {.is_in_row = is_in_row,
            .is_in_bar = hud.layout().has_menu_bar(),
            // Nobody may forget it because they hid everything in their view.
            .is_always_shown = (look.is_on || look.is_coming) && !hud.is_shown()};
}

void MicrophonePass::prepare(PlayerHud& hud, const MicrophoneLook& look, bool is_covered) {
    constexpr auto kRadius = SideButtons::kRadiusMetres;
    drawing_.prepare(kPictures, hud.layout().has_menu_bar());
    if (look.pressed > 0.0F) {
        hud.wake();
    }
    const auto wanted = wish(hud, look);
    if (std::exchange(hung_, wanted) != wanted) {
        hud.put({.name = std::string{kName},
                 .point = wanted.is_in_row ? HudPoint::Left : HudPoint::TopRight,
                 .half_width_metres = kRadius,
                 .half_height_metres = kRadius,
                 .is_in_row = wanted.is_in_row,
                 .half_row_metres = wanted.is_in_bar ? SideButtons::kHalfSlotMetres : 0.0F,
                 .importance = 90,
                 .always_shown = wanted.is_always_shown});
    }
    place_ = is_covered ? std::nullopt : hud.target_of(kName, kRadius);
    is_drawn_ = look.is_on || look.is_coming || !is_covered;
}

void MicrophonePass::encode(id<MTLRenderCommandEncoder> encoder, const PlayerHud& hud,
                            const MicrophoneLook& look) const {
    const bool is_wanted = look.is_on || look.is_coming;
    auto rest = RestLook::of(is_wanted ? 1.0F : hud.awake());
    rest.size *= std::lerp(kSmall, 1.0F, look.out);
    const auto number = (is_wanted ? 1U : 0U) + (look.out > 0.5F ? 2U : 0U);
    auto button = drawing_.button(number, hud.place_of(kName), {.pressed = look.pressed}, rest);
    if (!button || !is_drawn_) {
        return;
    }
    button->disc = look.is_on ? kGreen : look.is_coming ? kAmber : simd_float4{};
    button->level = look.is_on ? std::max(look.level, kLowestLevel) : 0.0F;
    drawing_.encode(encoder, {&*button, 1});
}

}  // namespace vw::client
