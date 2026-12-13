#pragma once

#include <VWClient/Land/DrawnLand.hpp>
#include <VWClient/Render/FarLandPass.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ViewBounds.hpp>
#include <VWClientCore/Graphics/GraphicsKind.hpp>
#include <VWClientCore/Land/LandScene.hpp>

#include <array>
#include <span>

namespace vw::client {

/// Draws all water over the land already drawn.
class WaterPass {
public:
    explicit WaterPass(const PipelineFactory& factory);

    /// The sea.
    void encode(id<MTLRenderCommandEncoder> encoder, GraphicsStep step, bool is_painted) const;
    /// Rivers and lakes on the land around, and on that further away as it was drawn.
    void encode_rivers(id<MTLRenderCommandEncoder> encoder, const DrawnLand& near,
                       const LandScene& scene, std::span<const FarLandPass::Shown> far,
                       const ViewBounds& bounds, GraphicsStep step, bool is_painted) const;

private:
    static void encode_far_rivers(id<MTLRenderCommandEncoder> encoder,
                                  const FarLandPass::Shown& tile);

    /// One for each step up to GraphicsStep::High.
    using Pipelines = std::array<PaintablePipeline, 3>;
    [[nodiscard]] static Pipelines make_pipelines(const PipelineFactory& factory, NSString* vertex);

    Pipelines sea_;
    Pipelines rivers_;
    id<MTLDepthStencilState> depth_;
};

}  // namespace vw::client
