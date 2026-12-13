#include <VWClient/Hud/SideButtonsPass.hpp>

#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/Hud/RestLook.hpp>
#include <VWClientCore/Menu/SideButtons.hpp>

#import <Foundation/Foundation.h>

#include <algorithm>
#include <array>
#include <string>
#include <utility>

namespace vw::client {
namespace {

constexpr auto kRadius = SideButtons::kRadiusMetres;

std::string_view name_of(const ButtonLook& button) {
    return SideButtons::kAll[button.number].name;
}

HudPoint wanted_point() {
    return [NSUserDefaults.standardUserDefaults boolForKey:@"ButtonsOnRight"] ? HudPoint::Right
                                                                              : HudPoint::Left;
}

}  // namespace

SideButtonsPass::SideButtonsPass(const PipelineFactory& factory, id<MTLDevice> device)
    : pipeline_(factory.make_pipeline(@"round_button_vertex", @"round_button_fragment",
                                      Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::CoverAll)),
      pictures_(device) {}

void SideButtonsPass::prepare(PlayerHud& hud, std::span<const ButtonLook> buttons, Shown shown) {
    shown_ = shown;
    pictures_.update(buttons);
    hang(hud, buttons, shown == Shown::No);
    if (std::ranges::any_of(buttons, [](const ButtonLook& look) { return look.pressed > 0.0F; })) {
        hud.wake();
    }
    const bool is_seen = shown == Shown::Yes || shown == Shown::Elsewhere;
    row_.clear();
    std::ranges::transform(buttons, std::back_inserter(row_), [&](const ButtonLook& button) {
        return is_seen ? hud.target_of(name_of(button), kRadius) : std::nullopt;
    });
    places_ = row_;
    if (shown != Shown::Yes) {
        std::ranges::fill(places_, std::nullopt);
    }
}

void SideButtonsPass::hang(PlayerHud& hud, std::span<const ButtonLook> buttons, bool is_hidden) {
    const auto point = is_hidden ? std::nullopt : std::optional{wanted_point()};
    if (std::exchange(point_, point) == point) {
        return;
    }
    for (const auto& button : buttons) {
        if (!point) {
            hud.take_off(name_of(button));
            continue;
        }
        // Without the first one nobody could open the menu to show the others again.
        hud.put({.name = std::string{name_of(button)},
                 .point = *point,
                 .half_width_metres = kRadius,
                 .half_height_metres = kRadius,
                 .is_in_row = true,
                 .importance = 100 - static_cast<int>(button.number),
                 .always_shown = button.number == 0});
    }
}

void SideButtonsPass::encode(id<MTLRenderCommandEncoder> encoder, const PlayerHud& hud,
                             std::span<const ButtonLook> buttons) const {
    if (shown_ != Shown::Yes) {
        return;
    }
    std::array<VWRoundButton, SideButtons::kAll.size()> drawn{};
    std::size_t count = 0;
    for (std::size_t i = 0; i < std::min(buttons.size(), pictures_.count()); ++i) {
        if (const auto place = hud.place_of(name_of(buttons[i]))) {
            // News must not go unseen.
            const auto look = RestLook::of(buttons[i].count > 0 ? 1.0F : hud.awake());
            const auto radius = kRadius * look.size;
            drawn[count++] = {place->centre, place->right * radius, place->up * radius,
                              buttons[i].pressed, static_cast<unsigned int>(i), look.opacity};
        }
    }
    if (count == 0) {
        return;
    }
    const float half_side = ButtonPictures::kHalfSide;
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBytes:drawn.data()
                     length:count * sizeof(VWRoundButton)
                    atIndex:VWBufferIndexRoundButton];
    [encoder setVertexBytes:&half_side length:sizeof(half_side) atIndex:VWBufferIndexButtonSide];
    [encoder setFragmentTexture:pictures_.texture() atIndex:VWTextureIndexPicture];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip
                vertexStart:0
                vertexCount:4
              instanceCount:count];
}

}  // namespace vw::client
