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

    /// Whether each pixel works out the look of the ground or reads it from KeptGroundPictures.
    /// For Painted see PaintablePipeline.
    enum class Look { WorkedOut, Kept, Painted };

    void encode(id<MTLRenderCommandEncoder> encoder, const DrawnLand& land,
                const LandScene& scene, simd_float3 eye, const ViewBounds& bounds, Look look) const;

private:
    struct Level {
        id<MTLBuffer> triangles;
        NSUInteger index_count;
    };

    PaintablePipeline worked_out_;
    id<MTLRenderPipelineState> kept_;
    id<MTLDepthStencilState> depth_;
    std::array<Level, LandMesh::kLevels> levels_;
};

}  // namespace vw::client
