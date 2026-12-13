#include <VWClient/Map/OverviewPass.hpp>

#include <VWClient/Map/MapPictures.hpp>
#include <VWClient/Render/PlacedPiece.hpp>
#include <VWClientCore/Land/LandScene.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <algorithm>
#include <cmath>
#include <ranges>
#include <vector>

namespace vw::client {

namespace {

/// Wider views than this would be nothing but the tops of hills.
constexpr float kCalmMetres = 5'000.0F;

/// How far a river or a lake stands above the ground there, or is below it.
__fp16 depth_of_water(const OverviewTile& tile, std::size_t x, std::size_t z) {
    constexpr float kDry = -4.0F;
    const auto& water = tile.water();
    if (!water || water->sample(x, z) == WaterSheet::kNone) {
        return static_cast<__fp16>(kDry);
    }
    const auto level =
        static_cast<float>(water->sample(x, z)) * OverviewTile::height_unit(tile.id().level);
    return static_cast<__fp16>(std::max(level - tile.sample(x, z), kDry));
}

}  // namespace

OverviewPass::OverviewPass(id<MTLLibrary> library)
    : device_(library.device),
      pipeline_(MapPictures::make_pipeline(library, @"map_tile_vertex", @"map_tile_fragment")) {}

void OverviewPass::load(const LandSurvey::Tiles& tiles) {
    std::erase_if(loaded_, [&](const auto& entry) { return !tiles.contains(entry.first); });
    for (const auto& [id, tile] : tiles) {
        const auto known = loaded_.find(id);
        if (known == loaded_.end() || known->second.version != tile->version()) {
            loaded_.insert_or_assign(id, Loaded{tile->version(), upload(*tile)});
        }
    }
}

void OverviewPass::encode(id<MTLRenderCommandEncoder> encoder, const MapView& view,
                          const VWMapSheet& sheet) const {
    [encoder setRenderPipelineState:pipeline_];
    [encoder setVertexBytes:&sheet length:sizeof(sheet) atIndex:VWMapBufferIndexSheet];
    [encoder setFragmentBytes:&sheet length:sizeof(sheet) atIndex:VWMapBufferIndexSheet];
    const LandScene scene{Scene{view.middle()}};
    for (const auto& [id, loaded] : loaded_ | std::views::reverse) {
        const auto is_far = id.level == OverviewTile::kFar;
        if (!is_far && view.reach() > LandSurvey::kNearReachMetres) {
            continue;
        }
        const auto shape = scene.shape_of(id);
        const auto [low, high] = shape.box(0.0, 0.0);
        const auto reach = double{view.reach()};
        if (low.x >= reach || low.z >= reach || high.x <= -reach || high.z <= -reach) {
            continue;
        }
        // Slopes measured over a longer way are gentler, but should look the same.
        const VWMapTile tile{
            PlacedPiece::of(shape, static_cast<float>(id.cell_metres()), kSeaLevelMetres),
            is_far ? 7.0F : 4.0F,
            is_far ? std::clamp(view.reach() / kCalmMetres - 1.0F, 0.0F, 2.5F) : 0.0F};
        [encoder setVertexBytes:&tile length:sizeof(tile) atIndex:VWMapBufferIndexTile];
        [encoder setFragmentBytes:&tile length:sizeof(tile) atIndex:VWMapBufferIndexTile];
        [encoder setFragmentTexture:loaded.heights atIndex:VWTextureIndexPicture];
        [encoder drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
    }
}

id<MTLTexture> OverviewPass::upload(const OverviewTile& tile) const {
    constexpr auto kSide = OverviewTile::kSamplesPerSide;
    std::vector<__fp16> metres;
    metres.reserve(2 * kSide * kSide);
    for (std::size_t z = 0; z < kSide; ++z) {
        for (std::size_t x = 0; x < kSide; ++x) {
            metres.push_back(static_cast<__fp16>(tile.sample(x, z)));
            metres.push_back(depth_of_water(tile, x, z));
        }
    }
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRG16Float
                                                           width:kSide
                                                          height:kSide
                                                       mipmapped:NO];
    id<MTLTexture> heights = [device_ newTextureWithDescriptor:descriptor];
    heights.label = @"Map: heights";
    [heights replaceRegion:MTLRegionMake2D(0, 0, kSide, kSide)
               mipmapLevel:0
                 withBytes:metres.data()
               bytesPerRow:2 * kSide * sizeof(__fp16)];
    return heights;
}

}  // namespace vw::client
