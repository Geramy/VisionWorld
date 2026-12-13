#include <VWClient/Render/TerrainPass.hpp>

#include <VWClient/Render/Upload.hpp>

namespace vw::client {

TerrainPass::TerrainPass(const PipelineFactory& factory, id<MTLDevice> device,
                         const PreviewTerrain& terrain)
    : pipeline_(factory.make_pipeline(@"terrain_vertex", @"terrain_fragment", Blending::Opaque)),
      depth_(factory.make_depth_state(DepthUse::Ground)),
      vertices_(upload(device, terrain.vertices(), @"Built-in land: points")),
      indices_(upload(device, terrain.indices(), @"Built-in land: triangles")),
      index_count_(terrain.indices().size()) {}

void TerrainPass::encode(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    draw(encoder);
}

void TerrainPass::draw(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setVertexBuffer:vertices_ offset:0 atIndex:VWBufferIndexVertices];
    [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                        indexCount:index_count_
                         indexType:MTLIndexTypeUInt32
                       indexBuffer:indices_
                 indexBufferOffset:0];
}

}  // namespace vw::client
