#pragma once

#include <VWClient/Land/FarLand.hpp>
#include <VWClient/Render/FarLandChoice.hpp>
#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Render/LandSight.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::client {

/// Draws the land beyond the chunks as far as FarSight reaches, and nothing where finer
/// land is drawn.
class FarLandPass {
public:
    FarLandPass(const PipelineFactory& factory, id<MTLDevice> device);

    void encode(id<MTLRenderCommandEncoder> encoder, const FarLandChoice::Land& land,
                const LandSight& sight, bool is_painted);

    /// A tile of which something is in view.
    struct Shown {
        /// Stays valid until the next encode().
        const FarLandChoice::Tile* tile;
        /// A bit for each block that is drawn.
        std::uint64_t blocks;

        [[nodiscard]] bool has(std::size_t block) const { return (blocks >> block & 1U) != 0; }
    };
    /// What encode() drew last, for the water on it.
    [[nodiscard]] const std::vector<Shown>& shown() const { return shown_; }
    /// Of the triangles that encode() drew last, for both eyes together.
    [[nodiscard]] std::size_t corners() const;

private:
    /// A bit for each.
    [[nodiscard]] static std::uint64_t blocks_in_view(const FarLandChoice::Tile& tile, const ViewBounds& bounds);
    void encode_tile(id<MTLRenderCommandEncoder> encoder, const Shown& tile) const;

    PaintablePipeline pipeline_;
    id<MTLDepthStencilState> depth_;
    /// For cells that are 1, 2, 4, 8 and 16 wide; see FarMesh.
    std::array<id<MTLBuffer>, FarMesh::kWidths> ground_;
    std::array<id<MTLBuffer>, FarMesh::kWidths> skirts_;
    FarLandChoice choice_;
    std::vector<Shown> shown_;
};

}  // namespace vw::client
