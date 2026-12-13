#include <VWClient/Hud/MicrophonePass.hpp>

#include <VWClient/App/WatchedSetting.hpp>
#include <VWClientCore/Hud/RestLook.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>

#import <Foundation/Foundation.h>

#include <algorithm>
#include <array>
#include <string>
#include <utility>

namespace vw::client {
namespace {

constexpr std::string_view kName = "microphone";
/// Off and on.
constexpr std::array kPictures{ButtonLook{.name = kName, .symbol = "mic.slash.fill"},
                               ButtonLook{.name = kName, .symbol = "mic.fill"}};
constexpr simd_float3 kGrey{0.10F, 0.10F, 0.11F};
constexpr simd_float3 kGreen{0.02F, 0.27F, 0.09F};
/// So that on looks different from off even in silence.
constexpr float kLowestLevel = 0.12F;

}  // namespace

MicrophonePass::MicrophonePass(const PipelineFactory& factory, id<MTLDevice> device)
    : drawing_(factory, device) {}

MicrophonePass::Wish MicrophonePass::wish(const PlayerHud& hud, const MicrophoneLook& look) {
    const bool is_in_row = hud.layout().has_microphone_in_row;
    const bool is_right = WatchedSetting::now<[] {
        return [NSUserDefaults.standardUserDefaults boolForKey:@"ButtonsOnRight"] == YES;
    }>();
    return {.point = !is_in_row ? HudPoint::TopRight
                     : is_right ? HudPoint::Right
                                : HudPoint::Left,
            .is_in_row = is_in_row,
            // Nobody may forget it because they hid everything in their view.
            .is_always_shown = look.is_on && !hud.is_shown()};
}

void MicrophonePass::prepare(PlayerHud& hud, const MicrophoneLook& look, bool is_covered) {
    constexpr auto kRadius = SideButtons::kRadiusMetres;
    drawing_.prepare(kPictures);
    if (look.pressed > 0.0F) {
        hud.wake();
    }
    const auto wanted = wish(hud, look);
    if (std::exchange(hung_, wanted) != wanted) {
        hud.put({.name = std::string{kName},
                 .point = wanted.point,
                 .half_width_metres = kRadius,
                 .half_height_metres = kRadius,
                 .is_in_row = wanted.is_in_row,
                 .importance = 90,
                 .always_shown = wanted.is_always_shown});
    }
    place_ = is_covered ? std::nullopt : hud.target_of(kName, kRadius);
    is_drawn_ = look.is_on || !is_covered;
}

void MicrophonePass::encode(id<MTLRenderCommandEncoder> encoder, const PlayerHud& hud,
                            const MicrophoneLook& look) const {
    const auto rest = RestLook::of(look.is_on ? 1.0F : hud.awake());
    auto button = drawing_.button(look.is_on ? 1 : 0, hud.place_of(kName), look.pressed, rest);
    if (!button || !is_drawn_) {
        return;
    }
    button->disc = look.is_on ? kGreen : kGrey;
    button->level = look.is_on ? std::max(look.level, kLowestLevel) : 0.0F;
    drawing_.encode(encoder, {&*button, 1});
}

}  // namespace vw::client
