#pragma once

#include <VWClient/Land/DrawnLand.hpp>
#include <VWClient/Render/FarLandPass.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ViewBounds.hpp>

#include <span>

namespace vw::client {

/// Draws all water over the land already drawn.
class WaterPass {
public:
    explicit WaterPass(const PipelineFactory& factory);

    /// The sea.
    void encode(id<MTLRenderCommandEncoder> encoder) const;
    /// Rivers and lakes on the land around, and on that further away as it was drawn.
    void encode_rivers(id<MTLRenderCommandEncoder> encoder, const DrawnLand& near,
                       std::span<const FarLandPass::Shown> far, const ViewBounds& bounds) const;

private:
    static void encode_far_rivers(id<MTLRenderCommandEncoder> encoder,
                                  const FarLandPass::Shown& tile);

    id<MTLRenderPipelineState> pipeline_;
    id<MTLRenderPipelineState> river_pipeline_;
    id<MTLDepthStencilState> depth_;
};

}  // namespace vw::client
