#pragma once

#include <VWClient/Land/DrawnLand.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ViewBounds.hpp>
#include <VWClientCore/Land/LandMesh.hpp>
#include <VWClientCore/Land/LandScene.hpp>

#include <array>

namespace vw::client {

/// Draws the server's land, finely where the player is and coarsely far away.
class LandPass {
public:
    LandPass(const PipelineFactory& factory, id<MTLDevice> device);

    void encode(id<MTLRenderCommandEncoder> encoder, const DrawnLand& land,
                const LandScene& scene, simd_float3 eye, const ViewBounds& bounds,
                bool is_painted) const;

private:
    struct Level {
        id<MTLBuffer> triangles;
        NSUInteger index_count;
    };

    PaintablePipeline pipeline_;
    id<MTLDepthStencilState> depth_;
    std::array<Level, LandMesh::kLevels> levels_;
};

}  // namespace vw::client
