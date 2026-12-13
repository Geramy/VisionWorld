#include <VWClient/Render/ViewBounds.hpp>

#include <algorithm>

namespace vw::client {

ViewBounds::ViewBounds(std::span<const VWViewUniforms> views) : eye_count_(std::min(views.size(), kMostEyes)) {
    constexpr simd_float4 kAcross{1, -1, 0, 0};
    constexpr simd_float4 kUp{0, 0, 1, -1};
    for (std::size_t eye = 0; eye < eye_count_; ++eye) {
        const auto& from_world = views[eye].projection_from_world;
        const auto side = [&](int column) {
            const auto& c = from_world.columns[column];
            return kAcross * c.x + kUp * c.y + c.w;
        };
        eyes_[eye] = {side(0), side(1), side(2), side(3), simd_transpose(from_world).columns[3]};
    }
}

bool ViewBounds::may_see(simd_float3 low, simd_float3 high) const {
    const auto middle = (low + high) * 0.5F;
    const auto half = (high - low) * 0.5F;
    // The corner that is furthest inside decides, for each side on its own.
    return std::any_of(eyes_.begin(), eyes_.begin() + eye_count_, [&](const Sides& eye) {
        const auto furthest = eye.x * middle.x + eye.y * middle.y + eye.z * middle.z + eye.offset +
                              simd_abs(eye.x) * half.x + simd_abs(eye.y) * half.y + simd_abs(eye.z) * half.z;
        const auto ahead = simd_dot(eye.ahead.xyz, middle) + eye.ahead.w + simd_dot(simd_abs(eye.ahead.xyz), half);
        return simd_reduce_min(furthest) >= 0.0F && ahead > 0.0F;
    });
}

}  // namespace vw::client
