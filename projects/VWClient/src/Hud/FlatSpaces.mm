#include <VWClient/Hud/FlatSpaces.hpp>

#include <algorithm>
#include <iterator>

namespace vw::client {

VWFlatSpace FlatSpaces::view(cp_drawable_t drawable) {
    VWFlatSpace space{.is_view = 1};
    const auto eyes = std::min(cp_drawable_get_view_count(drawable), std::size(space.clip_from_space));
    for (std::size_t i = 0; i < eyes; ++i) {
        const auto view_from_eye = cp_view_get_transform(cp_drawable_get_view(drawable, i));
        const auto clip_from_eye =
            cp_drawable_compute_projection(drawable, cp_axis_direction_convention_right_up_back, i);
        space.clip_from_space[i] = simd_mul(clip_from_eye, simd_inverse(view_from_eye));
    }
    return space;
}

VWFlatSpace FlatSpaces::room(cp_drawable_t drawable, const simd_float4x4& room_from_head) {
    auto space = view(drawable);
    const auto head_from_room = simd_inverse(room_from_head);
    for (auto& clip_from_space : space.clip_from_space) {
        clip_from_space = simd_mul(clip_from_space, head_from_room);
    }
    space.is_view = 0;
    return space;
}

}  // namespace vw::client
