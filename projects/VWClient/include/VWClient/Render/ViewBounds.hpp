#pragma once

#include <VWClient/Render/ShaderTypes.h>

#include <span>

namespace vw::client {

/// Tells what neither eye can see, so it need not be drawn.
class ViewBounds {
public:
    /// `views` must outlive this.
    explicit ViewBounds(std::span<const VWViewUniforms> views) : views_(views) {}

    /// True when at least one eye may see a part of the box.
    [[nodiscard]] bool may_see(simd_float3 low, simd_float3 high) const;

private:
    std::span<const VWViewUniforms> views_;
};

}  // namespace vw::client
