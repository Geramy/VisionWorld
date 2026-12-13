#pragma once

#include <VWClient/Render/ShaderTypes.h>

#include <array>
#include <cstddef>
#include <span>

namespace vw::client {

/// Tells what neither eye can see, so it need not be drawn.
class ViewBounds {
public:
    explicit ViewBounds(std::span<const VWViewUniforms> views);

    /// True when at least one eye may see a part of the box.
    [[nodiscard]] bool may_see(simd_float3 low, simd_float3 high) const;

private:
    /// The left, right, lower and upper side of what one eye sees. Each is a plane with its
    /// own place in every vector, above 0 inside the view.
    struct Sides {
        simd_float4 x, y, z, offset;
        /// How far it is ahead of the eye.
        simd_float4 ahead;
    };
    static constexpr std::size_t kMostEyes = 2;

    std::array<Sides, kMostEyes> eyes_{};
    std::size_t eye_count_;
};

}  // namespace vw::client
