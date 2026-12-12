#include <VWClient/Render/TerrainPass.hpp>

namespace vw::client {
namespace {

template <typename T>
id<MTLBuffer> upload(id<MTLDevice> device, const std::vector<T>& items) {
    return [device newBufferWithBytes:items.data()
                               length:items.size() * sizeof(T)
                              options:MTLResourceStorageModeShared];
}

}  // namespace

TerrainPass::TerrainPass(const PipelineFactory& factory, id<MTLDevice> device,
                         const PreviewTerrain& terrain)
    : pipeline_(factory.make_pipeline(@"terrain_vertex", @"terrain_fragment", Blending::Opaque)),
      depth_(factory.make_depth_state(DepthUse::TestAndWrite)),
      vertices_(upload(device, terrain.vertices())),
      indices_(upload(device, terrain.indices())),
      index_count_(terrain.indices().size()) {}

void TerrainPass::encode(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setRenderPipelineState:pipeline_];
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBuffer:vertices_ offset:0 atIndex:VWBufferIndexVertices];
    [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                        indexCount:index_count_
                         indexType:MTLIndexTypeUInt32
                       indexBuffer:indices_
                 indexBufferOffset:0];
}

}  // namespace vw::client
