#pragma once

#include <VWClient/Land/PlacedPatch.hpp>
#include <VWClient/Render/KeptGroundPictures.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/LandSight.hpp>
#include <VWClientCore/Land/LandMesh.hpp>

#include <array>
#include <span>

namespace vw::client {

/// Draws the server's land, finely where the player is and coarsely far away.
class LandPass {
public:
    LandPass(const PipelineFactory& factory, id<MTLDevice> device);

    /// Whether each pixel works out the look of the ground or reads it from KeptGroundPictures.
    /// KeptWhole uses the shader for all kinds of ground also where SoftLand would do. For Painted
    /// see PaintablePipeline.
    enum class Look { WorkedOut, Kept, KeptWhole, Painted };

    /// `kept` is asked for where each piece lies in the pictures.
    void encode(id<MTLRenderCommandEncoder> encoder, std::span<const PlacedPatch> land, const LandSight& sight,
                Look look, const KeptGroundPictures& kept) const;

private:
    [[nodiscard]] id<MTLRenderPipelineState> pipeline_for(const LandPatch& patch, Look look) const;

    struct Level {
        id<MTLBuffer> triangles;
        NSUInteger index_count;
    };

    PaintablePipeline worked_out_;
    id<MTLRenderPipelineState> kept_;
    /// For land without bare rock.
    id<MTLRenderPipelineState> kept_soft_;
    id<MTLDepthStencilState> depth_;
    std::array<Level, LandMesh::kLevels> levels_;
};

}  // namespace vw::client
