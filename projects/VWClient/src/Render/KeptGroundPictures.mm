#include <VWClient/Render/KeptGroundPictures.hpp>

#include <VWShared/Core/WorldPosition.hpp>

#include <cmath>

namespace vw::client {
namespace {

static_assert(static_cast<std::size_t>(VWKeptRings) == KeptTile::kRings &&
              VWKeptPoints == KeptTile::kPoints * KeptTile::kPerSide);
static_assert(double{VW_KEPT_REACH_METRES} ==
              KeptTile::metres_of(0) * static_cast<double>(KeptTile::kPerSide - 1) / 2);

/// A player who runs needs about one. After a jump everything is there in under two seconds,
/// and the widest ring in the first quarter of one.
constexpr std::size_t kTilesPerFrame = 16;

/// After this the widest picture repeats.
constexpr double kPeriodMetres = KeptTile::metres_of(KeptTile::kRings - 1) * KeptTile::kPerSide;

id<MTLTexture> make_rings(id<MTLDevice> device, NSUInteger points, NSUInteger count) {
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                           width:points
                                                          height:points
                                                       mipmapped:NO];
    descriptor.textureType = MTLTextureType2DArray;
    descriptor.arrayLength = count;
    descriptor.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
    descriptor.storageMode = MTLStorageModePrivate;
    return [device newTextureWithDescriptor:descriptor];
}

float rest_of(double place, double period) {
    return static_cast<float>(place - std::floor(place / period) * period);
}

}  // namespace

KeptGroundPictures::KeptGroundPictures(id<MTLDevice> device, id<MTLLibrary> library)
    : device_(device) {
    NSError* error = nil;
    pipeline_ = [device newComputePipelineStateWithFunction:[library newFunctionWithName:@"keep_ground"]
                                                      error:&error];
    NSCAssert(pipeline_ != nil, @"There is no pipeline for the pictures of the ground: %@", error);
}

void KeptGroundPictures::begin_anew(int points_per_tile) {
    points_ = points_per_tile;
    const auto points = static_cast<NSUInteger>(points_ * KeptTile::kPerSide);
    shares_ = make_rings(device_, points, VWKeptRings);
    tiles_ = make_rings(device_, points, VWKeptTileRings);
    ground_ = {};
}

bool KeptGroundPictures::update(id<MTLCommandBuffer> commands, const DrawnLand& land,
                                const Scene& scene, simd_float3 eye, const Look& look) {
    if (points_ != look.points_per_tile) {
        begin_anew(look.points_per_tile);
    }
    place(scene.origin(), eye);
    if (patches_ != land.patches) {
        patches_ = land.patches;
        ground_.look_again();
    }
    const auto tiles = ground_.renew(kTilesPerFrame, [&](const TerrainChunkId& chunk) -> KeptGround::Source {
        const auto found = patches_.find(chunk);
        return found == patches_.end() ? nullptr : found->second;
    });
    for (std::size_t ring = 0; ring < KeptTile::kRings; ++ring) {
        shown_.reach[ring] = static_cast<float>(ground_.reach(ring));
    }
    if (tiles.empty()) {
        return true;
    }
    id<MTLComputeCommandEncoder> encoder = [commands computeCommandEncoder];
    encoder.label = @"Look of the ground";
    [encoder setComputePipelineState:pipeline_];
    look.textures.bind(encoder);
    look.noise.bind(encoder);
    [encoder setTexture:shares_ atIndex:VWTextureIndexKeptShares];
    [encoder setTexture:tiles_ atIndex:VWTextureIndexKeptTiles];
    for (const auto& tile : tiles) {
        make(encoder, tile, *patches_.at(tile.chunk()));
    }
    [encoder endEncoding];
    return false;
}

void KeptGroundPictures::place(const wire::WorldPosition& origin, simd_float3 eye) {
    const auto from_origin = [](std::int32_t sector, float local) {
        return static_cast<double>(sector) * double{kSectorSizeMetres} + double{local};
    };
    const auto x = from_origin(origin.sector_x(), origin.local().x());
    const auto z = from_origin(origin.sector_z(), origin.local().z());
    ground_.move_to(x + double{eye.x}, z + double{eye.z});
    shown_.middle = {eye.x, eye.z};
    shown_.offset = {rest_of(x, kPeriodMetres), rest_of(z, kPeriodMetres)};
}

void KeptGroundPictures::make(id<MTLComputeCommandEncoder> encoder, const KeptTile& tile,
                              const LandPatch& patch) const {
    const auto points = static_cast<NSUInteger>(points_);
    constexpr NSUInteger kGroup = 8;
    const auto size = KeptTile::metres_of(tile.ring);
    const auto in_pattern = [&](std::int64_t number) {
        return rest_of(static_cast<double>(number) * size, double{VWGroundPeriodMetres});
    };
    const VWKeptTile made{
        .at = {static_cast<unsigned int>(tile.column() * points), static_cast<unsigned int>(tile.row() * points)},
        .ring = static_cast<unsigned int>(tile.ring),
        .metres_per_point = static_cast<float>(size / points_),
        .in_chunk = {static_cast<float>(tile.x_in_chunk()), static_cast<float>(tile.z_in_chunk())},
        .place = {in_pattern(tile.x), in_pattern(tile.z)},
        .sea_height = kSeaLevelMetres};
    [encoder setBuffer:patch.points offset:0 atIndex:VWBufferIndexVertices];
    [encoder setBytes:&made length:sizeof(made) atIndex:VWBufferIndexLand];
    [encoder dispatchThreadgroups:MTLSizeMake(points / kGroup, points / kGroup, 1)
            threadsPerThreadgroup:MTLSizeMake(kGroup, kGroup, 1)];
}

void KeptGroundPictures::bind(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setFragmentTexture:shares_ atIndex:VWTextureIndexKeptShares];
    [encoder setFragmentTexture:tiles_ atIndex:VWTextureIndexKeptTiles];
    [encoder setFragmentBytes:&shown_ length:sizeof(shown_) atIndex:VWBufferIndexLand];
}

}  // namespace vw::client
