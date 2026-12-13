#pragma once

#include <VWClient/Land/DrawnLand.hpp>
#include <VWClient/Land/FarLand.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Render/ViewBounds.hpp>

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

    void encode(id<MTLRenderCommandEncoder> encoder, const FarLand& far, const DrawnLand& near,
                simd_float3 eye, const ViewBounds& bounds);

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
    struct Scene {
        const FarLand& far;
        const DrawnLand& near;
        simd_float3 eye;
        const ViewBounds& bounds;
    };

    /// Empty when nothing of it is in view.
    [[nodiscard]] static std::optional<Shown> show(const OverviewTileId& id, const FarPatch& patch,
                                                   const Scene& scene);
    void encode_tile(id<MTLRenderCommandEncoder> encoder, const Shown& tile) const;

    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    /// By the size of the cells.
    std::map<std::size_t, id<MTLBuffer>> triangles_;
    std::vector<Shown> shown_;
};

}  // namespace vw::client
