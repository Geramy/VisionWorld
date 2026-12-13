#include <VWClient/Render/WaterPass.hpp>

#include <VWClient/Render/SeaShape.h>
#include <VWClientCore/Land/WaterMesh.hpp>
#include <VWShared/Globe/Ball.hpp>

namespace vw::client {

static_assert(sizeof(WaterPoint) == 3 * sizeof(float));
static_assert(double{VWPlanetRadiusMetres} == globe::Ball::kRadiusMetres);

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
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0
                vertexCount:6 * VWSeaRings * VWSeaSpokes];
}

void WaterPass::encode_rivers(id<MTLRenderCommandEncoder> encoder, std::span<const PlacedPatch> near,
                              std::span<const FarLandPass::Shown> far,
                              const ViewBounds& bounds, GraphicsStep step, bool is_painted) const {
    [encoder setRenderPipelineState:rivers_[static_cast<std::size_t>(step)].get(is_painted)];
    [encoder setDepthStencilState:depth_];
    for (const auto& tile : far) {
        if (tile.tile->patch->water != nil) {
            encode_far_rivers(encoder, tile);
        }
    }
    for (const auto& placed : near) {
        if (placed.patch->water == nil || !placed.is_in_view(bounds)) {
            continue;
        }
        [encoder setVertexBuffer:placed.patch->water offset:0 atIndex:VWBufferIndexVertices];
        [encoder setVertexBytes:&placed.piece length:sizeof(placed.piece) atIndex:VWBufferIndexLand];
        [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:placed.patch->water_points];
    }
}

void WaterPass::encode_far_rivers(id<MTLRenderCommandEncoder> encoder,
                                  const FarLandPass::Shown& tile) {
    const auto& patch = *tile.tile->patch;
    const auto& piece = tile.tile->shown.piece;
    const auto& starts = patch.water_starts;
    [encoder setVertexBuffer:patch.water offset:0 atIndex:VWBufferIndexVertices];
    [encoder setVertexBytes:&piece length:sizeof(piece) atIndex:VWBufferIndexLand];
    FarMesh::each_run([&](std::size_t block) { return tile.has(block); },
                      [&](std::size_t first, std::size_t count) {
                          if (starts[first] == starts[first + count]) {
                              return;
                          }
                          [encoder drawPrimitives:MTLPrimitiveTypeTriangle
                                      vertexStart:starts[first]
                                      vertexCount:starts[first + count] - starts[first]];
                      });
}

}  // namespace vw::client
