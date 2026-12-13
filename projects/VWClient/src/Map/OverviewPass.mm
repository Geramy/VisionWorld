#include <VWClient/Map/OverviewPass.hpp>

#include <VWClient/Map/MapPictures.hpp>
#include <VWClient/Render/PlacedPiece.hpp>
#include <VWClientCore/Land/LandScene.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <algorithm>
#include <cmath>
#include <ranges>
#include <utility>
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
      pipeline_(MapPictures::make_pipeline(library, @"map_tile_vertex", @"map_tile_fragment")),
      making_(dispatch_queue_create("Map", dispatch_queue_attr_make_with_qos_class(
                                               DISPATCH_QUEUE_SERIAL, QOS_CLASS_USER_INITIATED, 0))) {}

void OverviewPass::learn(const LandSurvey::Tiles& tiles) {
    tiles_ = tiles;
    is_old_ = true;
}

bool OverviewPass::update(bool is_seen, TimePoint now) {
    bool is_new = false;
    if (auto* news = news_->take()) {
        shown_ = std::exchange(*news, nullptr);
        is_waiting_ = false;
        is_new = true;
    }
    if (!is_seen) {
        if (!is_waiting_ && shown_ != nullptr && !last_use_.is_recent(now)) {
            shown_ = nullptr;
            is_old_ = true;
        }
        return is_new;
    }
    last_use_.use(now);
    if (is_old_ && !is_waiting_) {
        is_old_ = false;
        is_waiting_ = true;
        const auto news = news_;
        const auto tiles = tiles_;
        const auto known = shown_;
        id<MTLDevice> device = device_;
        dispatch_async(making_, ^{
          @autoreleasepool {
              news->publish(make(device, tiles, known.get()));
          }
        });
    }
    return is_new;
}

std::shared_ptr<const OverviewPass::Pictures> OverviewPass::make(id<MTLDevice> device, const LandSurvey::Tiles& tiles,
                                                                 const Pictures* known) {
    auto made = std::make_shared<Pictures>();
    for (const auto& [id, tile] : tiles) {
        const auto same = known == nullptr ? Pictures::const_iterator{} : known->find(id);
        const bool is_there = known != nullptr && same != known->end() && same->second.version == tile->version();
        made->emplace(id, is_there ? same->second : Loaded{tile->version(), upload(device, *tile)});
    }
    return made;
}

void OverviewPass::encode(id<MTLRenderCommandEncoder> encoder, const MapView& view,
                          const VWMapSheet& sheet) const {
    if (is_empty()) {
        return;
    }
    [encoder setRenderPipelineState:pipeline_];
    [encoder setVertexBytes:&sheet length:sizeof(sheet) atIndex:VWMapBufferIndexSheet];
    [encoder setFragmentBytes:&sheet length:sizeof(sheet) atIndex:VWMapBufferIndexSheet];
    const LandScene scene{Scene{view.middle()}};
    for (const auto& [id, loaded] : *shown_ | std::views::reverse) {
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

id<MTLTexture> OverviewPass::upload(id<MTLDevice> device, const OverviewTile& tile) {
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
    id<MTLTexture> heights = [device newTextureWithDescriptor:descriptor];
    heights.label = @"Map: heights";
    [heights replaceRegion:MTLRegionMake2D(0, 0, kSide, kSide)
               mipmapLevel:0
                 withBytes:metres.data()
               bytesPerRow:2 * kSide * sizeof(__fp16)];
    return heights;
}

}  // namespace vw::client
