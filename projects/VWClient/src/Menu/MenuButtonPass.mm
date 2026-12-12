#include <VWClient/Menu/MenuButtonPass.hpp>

#include <VWClient/Map/MapSettings.hpp>
#include <VWClientCore/Menu/MenuButtonLook.hpp>

#include <utility>

namespace vw::client {
namespace {

constexpr auto kName = "menu";
constexpr auto kRadius = MenuButtonLook::kRadiusMetres;

}  // namespace

void MenuButtonPass::hang(PlayerHud& hud, bool is_hidden) {
    const auto point = is_hidden ? std::nullopt : std::optional{MapSettings::point()};
    if (std::exchange(point_, point) == point) {
        return;
    }
    if (point) {
        hud.put({.name = kName,
                 .point = *point,
                 .half_width_metres = kRadius,
                 .half_height_metres = kRadius,
                 .always_shown = true});
    } else {
        hud.take_off(kName);
    }
}

void MenuButtonPass::encode(id<MTLRenderCommandEncoder> encoder, const PlayerHud& hud,
                            float pressed) {
    target_ = hud.target_of(kName, kRadius);
    if (const auto place = hud.place_of(kName)) {
        drawing_.encode(encoder,
                        {place->centre, place->right * kRadius, place->up * kRadius, pressed});
    }
}

}  // namespace vw::client
