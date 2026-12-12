#include <VWClient/Menu/MenuButtonPass.hpp>

#include <VWClient/Render/ViewPlace.hpp>
#include <VWClientCore/Menu/MenuButtonLook.hpp>

namespace vw::client {
namespace {

constexpr auto kRadius = MenuButtonLook::kRadiusMetres;

ViewPlace place_in(const simd_float4x4& from_head) {
    return ViewPlace::at(from_head, MenuButtonLook::kYaw, MenuButtonLook::kPitch,
                         MenuButtonLook::kMetres);
}

wire::Vec3 plain(simd_float3 v) {
    return {v.x, v.y, v.z};
}

}  // namespace

void MenuButtonPass::encode(id<MTLRenderCommandEncoder> encoder,
                            const simd_float4x4& room_from_head,
                            const simd_float4x4& world_from_room, float pressed) {
    const auto in_room = place_in(room_from_head);
    target_ = RoundTarget{plain(in_room.centre), plain(in_room.right * kRadius),
                          plain(in_room.up * kRadius)};
    const auto place = place_in(simd_mul(world_from_room, room_from_head));
    drawing_.encode(encoder, {place.centre, place.right * kRadius, place.up * kRadius, pressed});
}

}  // namespace vw::client
