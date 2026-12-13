#include <VWClient/Render/WaterPass.hpp>

#include <VWClient/Render/SeaShape.h>
#include <VWClientCore/Land/WaterMesh.hpp>
#include <VWShared/Globe/Ball.hpp>

namespace vw::client {

static_assert(sizeof(WaterPoint) == 3 * sizeof(float));
static_assert(double{VWPlanetRadiusMetres} == globe::Ball::kRadiusMetres);

WaterPass::WaterPass(const PipelineFactory& factory)
    : pipeline_(factory.make_paintable(@"water_vertex", @"water_fragment", Blending::Transparent)),
      river_pipeline_(factory.make_paintable(@"river_vertex", @"water_fragment", Blending::Transparent)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)) {}

void WaterPass::encode(id<MTLRenderCommandEncoder> encoder, bool is_painted) const {
    [encoder setRenderPipelineState:pipeline_.get(is_painted)];
    [encoder setDepthStencilState:depth_];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0
                vertexCount:6 * VWSeaRings * VWSeaSpokes];
}

void WaterPass::encode_rivers(id<MTLRenderCommandEncoder> encoder, std::span<const PlacedPatch> near,
                              std::span<const FarLandPass::Shown> far,
                              const ViewBounds& bounds, bool is_painted) const {
    [encoder setRenderPipelineState:river_pipeline_.get(is_painted)];
    [encoder setDepthStencilState:depth_];
    for (const auto& tile : far) {
        if (tile.patch->water != nil) {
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
