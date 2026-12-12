#pragma once

#include <VWClient/Menu/HoldRing.hpp>
#include <VWClient/Render/PipelineFactory.hpp>

#include <simd/simd.h>

namespace vw::client {

/// Draws the ring that fills while the player pinches and holds.
class HoldRingPass {
public:
    explicit HoldRingPass(const PipelineFactory& factory);

    void encode(id<MTLRenderCommandEncoder> encoder, const HoldRing& ring,
                const simd_float4x4& room_from_head, const simd_float4x4& world_from_room) const;

private:
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
};

}  // namespace vw::client
