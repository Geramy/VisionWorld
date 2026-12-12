#pragma once

#include <VWClient/Render/PipelineFactory.hpp>

#include <simd/simd.h>

namespace vw::client {

/// Darkens the edges of the view while the player moves without their feet, which
/// keeps many people from feeling sick; see ComfortSettings. Also darkens the whole
/// view when asked.
class EdgeShadePass {
public:
    explicit EdgeShadePass(const PipelineFactory& factory);

    /// `forward` is where the head faces; see EdgeFade for `darkened`. `darkness` is
    /// that of the whole view.
    void encode(id<MTLRenderCommandEncoder> encoder, simd_float3 forward, float darkened,
                float darkness = 0.0F) const;

private:
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
};

}  // namespace vw::client
