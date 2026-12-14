#include <VWClient/Map/MapDiscPass.hpp>

#include <cstddef>

namespace vw::client {

static_assert(sizeof(MapMark) == sizeof(VWMapMark) &&
              offsetof(MapMark, size) == offsetof(VWMapMark, size) &&
              offsetof(MapMark, kind) == offsetof(VWMapMark, kind));
static_assert(static_cast<int>(MapMark::Kind::Person) == VWMapMarkPerson &&
              static_cast<int>(MapMark::Kind::North) == VWMapMarkNorth &&
              static_cast<int>(MapMark::Kind::Self) == VWMapMarkSelf &&
              static_cast<int>(MapMark::Kind::Close) == VWMapMarkClose &&
              static_cast<int>(MapMark::Kind::Marked) == VWMapMarkMarked &&
              static_cast<int>(MapMark::Kind::ZoomIn) == VWMapMarkZoomIn &&
              static_cast<int>(MapMark::Kind::ZoomOut) == VWMapMarkZoomOut &&
              static_cast<int>(MapMark::Kind::Land) == VWMapMarkLand);

MapDiscPass::MapDiscPass(const PipelineFactory& factory, DepthUse depth)
    : disc_pipeline_(factory.make_pipeline(@"map_disc_vertex", @"map_disc_fragment",
                                           Blending::Transparent)),
      mark_pipeline_(factory.make_pipeline(@"map_mark_vertex", @"map_mark_fragment",
                                           Blending::Transparent)),
      depth_(factory.make_depth_state(depth)) {}

void MapDiscPass::encode(id<MTLRenderCommandEncoder> encoder, const VWMapDisc& disc,
                         id<MTLTexture> land, std::span<const MapMark> marks) const {
    [encoder setDepthStencilState:depth_];
    [encoder setVertexBytes:&disc length:sizeof(disc) atIndex:VWMapBufferIndexDisc];
    [encoder setFragmentBytes:&disc length:sizeof(disc) atIndex:VWMapBufferIndexDisc];

    [encoder setRenderPipelineState:disc_pipeline_];
    [encoder setFragmentTexture:land atIndex:VWTextureIndexPicture];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];

    [encoder setRenderPipelineState:mark_pipeline_];
    [encoder setVertexBytes:marks.data() length:marks.size_bytes() atIndex:VWMapBufferIndexMarks];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip
                vertexStart:0
                vertexCount:4
              instanceCount:marks.size()];
}

}  // namespace vw::client
