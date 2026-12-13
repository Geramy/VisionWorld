#pragma once

#include <VWClient/Land/FarLand.hpp>
#include <VWClient/Render/FarLandChoice.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Render/ViewBounds.hpp>
#include <VWClientCore/Land/LandScene.hpp>

#include <array>
#include <cstddef>
#include <map>
#include <optional>
#include <vector>

namespace vw::client {

/// Draws the land beyond the chunks as far as FarSight reaches, and nothing where finer
/// land is drawn.
class FarLandPass {
public:
    FarLandPass(const PipelineFactory& factory, id<MTLDevice> device);

    void encode(id<MTLRenderCommandEncoder> encoder, const FarLandChoice::Land& land, simd_float3 eye,
                const ViewBounds& bounds, bool is_painted);

    /// A tile of which something is in view.
    struct Shown {
        VWLandPiece piece;
        /// Stays valid as long as the land that was drawn.
        const FarPatch* patch;
        /// How wide the cells of each block are, or 0 where it is left out; see FarMesh.
        std::array<std::size_t, FarMesh::kBlocks> cells;
    };
    /// What encode() drew last, for the water on it.
    [[nodiscard]] const std::vector<Shown>& shown() const { return shown_; }

private:
    /// Empty when nothing of it is in view.
    [[nodiscard]] static std::optional<Shown> show(const FarLandChoice::Tile& tile, const ViewBounds& bounds);
    void encode_tile(id<MTLRenderCommandEncoder> encoder, const Shown& tile) const;

    PaintablePipeline pipeline_;
    id<MTLDepthStencilState> depth_;
    /// By the size of the cells.
    std::map<std::size_t, id<MTLBuffer>> triangles_;
    FarLandChoice choice_;
    std::vector<Shown> shown_;
};

}  // namespace vw::client
