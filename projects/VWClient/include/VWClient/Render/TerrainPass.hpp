#pragma once

#include <VWClient/Render/PipelineFactory.hpp>
#include <VWClient/Terrain/PreviewTerrain.hpp>

namespace vw::client {

/// Draws the land.
class TerrainPass {
public:
    TerrainPass(const PipelineFactory& factory, id<MTLDevice> device, const PreviewTerrain& terrain);

    void encode(id<MTLRenderCommandEncoder> encoder) const;

    /// Only the triangles, for someone with a pipeline of their own. The points come
    /// in VWBufferIndexVertices.
    void draw(id<MTLRenderCommandEncoder> encoder) const;

private:
    id<MTLRenderPipelineState> pipeline_;
    id<MTLDepthStencilState> depth_;
    id<MTLBuffer> vertices_;
    id<MTLBuffer> indices_;
    NSUInteger index_count_;
};

}  // namespace vw::client
