#include <VWClient/Hud/FlatSpaces.hpp>

#include <VWClient/Render/ShaderPlaces.h>

namespace vw::client {

VWFlatSpace FlatSpaces::view(const EyePicture& picture) {
    VWFlatSpace space{.is_view = 1};
    for (std::size_t i = 0; i < picture.eye_count; ++i) {
        const auto& eye = picture.eyes[i];
        space.clip_from_space[i] = simd_mul(eye.clip_from_eye, simd_inverse(eye.head_from_eye));
    }
    return space;
}

VWFlatSpace FlatSpaces::room(const EyePicture& picture, const simd_float4x4& room_from_head) {
    auto space = view(picture);
    const auto head_from_room = simd_inverse(room_from_head);
    for (auto& clip_from_space : space.clip_from_space) {
        clip_from_space = simd_mul(clip_from_space, head_from_room);
    }
    space.is_view = 0;
    return space;
}

void FlatSpaces::bind(id<MTLRenderCommandEncoder> encoder, const VWFlatSpace& space) {
    [encoder setVertexBytes:&space length:sizeof(space) atIndex:VWBufferIndexFlatSpace];
}

}  // namespace vw::client
