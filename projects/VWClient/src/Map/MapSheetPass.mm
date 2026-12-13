#include <VWClient/Map/MapSheetPass.hpp>

#include <VWClient/Map/MapPictures.hpp>
#include <VWClient/Render/Upload.hpp>
#include <VWClientCore/Land/LandMesh.hpp>
#include <VWClientCore/Map/MapSheet.hpp>
#include <VWShared/Core/WorldPosition.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace vw::client {
namespace {

/// Cells of 2 m, as a pixel is a metre.
constexpr std::size_t kLevel = 1;

/// Seen from above, the skirts of a chunk are not there.
std::vector<std::uint32_t> triangles_without_skirts() {
    auto triangles = LandMesh::triangles(kLevel);
    const auto end = std::ranges::find_if(
        triangles, [](std::uint32_t point) { return point >= LandMesh::kGridPoints; });
    triangles.resize(static_cast<std::size_t>(end - triangles.begin()) / 3 * 3);
    return triangles;
}

}  // namespace

MapSheetPass::MapSheetPass(id<MTLLibrary> library)
    : land_pipeline_(
          MapPictures::make_pipeline(library, @"map_land_vertex", @"map_land_fragment")),
      built_in_pipeline_(
          MapPictures::make_pipeline(library, @"map_built_in_vertex", @"map_land_fragment")),
      own_land_(library),
      picture_(MapPictures::make_picture(library.device, MapSheet::kPixelsPerSide, true)) {
    const auto triangles = triangles_without_skirts();
    triangles_ = upload(library.device, triangles, @"Map: triangles");
    index_count_ = triangles.size();
}

void MapSheetPass::draw(id<MTLCommandBuffer> commands, const MapMoment& moment,
                        const TerrainPass& built_in, const MapLens::Place& middle) const {
    id<MTLRenderCommandEncoder> encoder = MapPictures::begin(commands, picture_);
    const VWMapSheet sheet{{middle.x, middle.z}, MapSheet::kMetres, moment.world.ground.sea_level(),
                           moment.ground_offset};
    encode_land(encoder, moment, built_in, sheet);
    encode_own_land(encoder, moment, sheet, static_cast<float>(MapSheet::kPixelsPerSide));
    [encoder endEncoding];

    id<MTLBlitCommandEncoder> blit = [commands blitCommandEncoder];
    [blit generateMipmapsForTexture:picture_];
    [blit endEncoding];
}

void MapSheetPass::encode_land(id<MTLRenderCommandEncoder> encoder, const MapMoment& moment,
                               const TerrainPass& built_in, const VWMapSheet& sheet) const {
    [encoder setVertexBytes:&sheet length:sizeof(sheet) atIndex:VWMapBufferIndexSheet];
    if (moment.world.ground.server_land() != nullptr) {
        draw_chunks(encoder, moment.world.ground.placed_land(), sheet);
    } else {
        [encoder setRenderPipelineState:built_in_pipeline_];
        built_in.draw(encoder);
    }
}

void MapSheetPass::encode_own_land(id<MTLRenderCommandEncoder> encoder, const MapMoment& moment,
                                   const VWMapSheet& sheet, float pixels) const {
    const auto middle = moment.world.scene.at({sheet.middle.x, 0, sheet.middle.y});
    own_land_.encode(encoder, moment.world.large_map.own_land, sheet, middle, pixels);
}

void MapSheetPass::draw_chunks(id<MTLRenderCommandEncoder> encoder, std::span<const PlacedPatch> land,
                               const VWMapSheet& sheet) const {
    const auto reach = sheet.metres / 2.0F;
    [encoder setRenderPipelineState:land_pipeline_];
    for (const auto& placed : land) {
        if (placed.low.x - sheet.middle.x >= reach || sheet.middle.x - placed.high.x >= reach ||
            placed.low.z - sheet.middle.y >= reach || sheet.middle.y - placed.high.z >= reach) {
            continue;
        }
        [encoder setVertexBuffer:placed.patch->points offset:0 atIndex:VWBufferIndexVertices];
        [encoder setVertexBytes:&placed.piece length:sizeof(placed.piece) atIndex:VWMapBufferIndexPiece];
        [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                            indexCount:index_count_
                             indexType:MTLIndexTypeUInt32
                           indexBuffer:triangles_
                     indexBufferOffset:0];
    }
}

}  // namespace vw::client
