#include <VWClient/Render/ViewBounds.hpp>

#include <algorithm>

namespace vw::client {
namespace {

bool may_see(const simd_float4x4& projection, simd_float3 low, simd_float3 high) {
    // How many corners lie beyond each side of the view, and behind the eye.
    simd_int4 outside{};
    int behind = 0;
    for (unsigned int corner = 0; corner < 8; ++corner) {
        const simd_float4 point{(corner & 1) != 0 ? high.x : low.x, (corner & 2) != 0 ? high.y : low.y,
                                (corner & 4) != 0 ? high.z : low.z, 1.0F};
        const auto clip = simd_mul(projection, point);
        outside += simd_int4{clip.x < -clip.w, clip.x > clip.w, clip.y < -clip.w, clip.y > clip.w};
        behind += clip.w <= 0.0F ? 1 : 0;
    }
    return std::max(simd_reduce_max(outside), behind) < 8;
}

}  // namespace

bool ViewBounds::may_see(simd_float3 low, simd_float3 high) const {
    return std::ranges::any_of(views_, [&](const VWViewUniforms& view) {
        return client::may_see(view.projection_from_world, low, high);
    });
}

}  // namespace vw::client
