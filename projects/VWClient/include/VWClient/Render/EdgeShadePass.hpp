#pragma once

#include <VWClient/Render/PipelineFactory.hpp>

#include <simd/simd.h>

namespace vw::client {

/// Darkens the edges of the view while the player moves without their feet, which
/// keeps many people from feeling sick. Launch with "-DarkenEdges NO", or use the
/// entrance window, to switch it off.
class EdgeShadePass {
public:
    explicit EdgeShadePass(const PipelineFactory& factory);

    /// `forward` is where the head faces. Does nothing at a standstill.
    void encode(id<MTLRenderCommandEncoder> encoder, simd_float3 forward,
                float metres_per_second) const;

private:
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
};

}  // namespace vw::client
