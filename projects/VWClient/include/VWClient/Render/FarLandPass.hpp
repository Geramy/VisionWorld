#pragma once

#include <VWClient/Land/DrawnLand.hpp>
#include <VWClient/Land/FarLand.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ViewBounds.hpp>

#include <map>

namespace vw::client {

/// Draws the land beyond the chunks as far as FarSight reaches, and nothing where finer
/// land is drawn.
class FarLandPass {
public:
    FarLandPass(const PipelineFactory& factory, id<MTLDevice> device);

    void encode(id<MTLRenderCommandEncoder> encoder, const FarLand& far, const DrawnLand& near,
                simd_float3 eye, const ViewBounds& bounds) const;

private:
    struct Scene {
        const FarLand& far;
        const DrawnLand& near;
        simd_float3 eye;
        const ViewBounds& bounds;
    };

    void encode_tile(id<MTLRenderCommandEncoder> encoder, const OverviewTileId& id,
                     const FarPatch& patch, const Scene& scene) const;

    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    /// By the size of the cells.
    std::map<std::size_t, id<MTLBuffer>> triangles_;
};

}  // namespace vw::client
