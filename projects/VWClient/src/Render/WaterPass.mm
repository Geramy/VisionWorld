#include <VWClient/Render/WaterPass.hpp>

#include <VWClient/Render/PlacedPiece.hpp>
#include <VWClientCore/Land/LandScene.hpp>
#include <VWClientCore/Land/WaterMesh.hpp>

namespace vw::client {

static_assert(sizeof(WaterPoint) == 3 * sizeof(float));

WaterPass::WaterPass(const PipelineFactory& factory)
    : sea_(make_pipelines(factory, @"water_vertex")),
      rivers_(make_pipelines(factory, @"river_vertex")),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)) {}

WaterPass::Pipelines WaterPass::make_pipelines(const PipelineFactory& factory, NSString* vertex) {
    const auto make = [&](NSString* fragment) {
        return factory.make_paintable(vertex, fragment, Blending::Transparent);
    };
    return {make(@"water_plain_fragment"), make(@"water_fragment"), make(@"water_fine_fragment")};
}

void WaterPass::encode(id<MTLRenderCommandEncoder> encoder, GraphicsStep step, bool is_painted) const {
    [encoder setRenderPipelineState:sea_[static_cast<std::size_t>(step)].get(is_painted)];
    [encoder setDepthStencilState:depth_];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:6];
}

void WaterPass::encode_rivers(id<MTLRenderCommandEncoder> encoder, const DrawnLand& near,
                              const LandScene& scene, std::span<const FarLandPass::Shown> far,
                              const ViewBounds& bounds, GraphicsStep step, bool is_painted) const {
    [encoder setRenderPipelineState:rivers_[static_cast<std::size_t>(step)].get(is_painted)];
    [encoder setDepthStencilState:depth_];
    for (const auto& tile : far) {
        if (tile.patch->water != nil) {
            encode_far_rivers(encoder, tile);
        }
    }
    for (const auto& [chunk, patch] : near.patches) {
        if (patch->water == nil) {
            continue;
        }
        const auto shape = scene.shape_of(chunk);
        if (!PlacedPiece::is_in_view(bounds, shape, patch->lowest, patch->highest)) {
            continue;
        }
        const auto piece = PlacedPiece::of(shape, 1.0F, kSeaLevelMetres);
        [encoder setVertexBuffer:patch->water offset:0 atIndex:VWBufferIndexVertices];
        [encoder setVertexBytes:&piece length:sizeof(piece) atIndex:VWBufferIndexLand];
        [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:patch->water_points];
    }
}

void WaterPass::encode_far_rivers(id<MTLRenderCommandEncoder> encoder,
                                  const FarLandPass::Shown& tile) {
    const auto& starts = tile.patch->water_starts;
    [encoder setVertexBuffer:tile.patch->water offset:0 atIndex:VWBufferIndexVertices];
    [encoder setVertexBytes:&tile.piece length:sizeof(tile.piece) atIndex:VWBufferIndexLand];
    FarMesh::each_run([&](std::size_t block) { return tile.cells[block] != 0 ? 1U : 0U; },
                      [&](std::size_t /*cell*/, std::size_t first, std::size_t count) {
                          if (starts[first] == starts[first + count]) {
                              return;
                          }
                          [encoder drawPrimitives:MTLPrimitiveTypeTriangle
                                      vertexStart:starts[first]
                                      vertexCount:starts[first + count] - starts[first]];
                      });
}

}  // namespace vw::client
