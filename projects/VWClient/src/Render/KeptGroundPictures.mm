#include <VWClient/Render/KeptGroundPictures.hpp>

#include <VWShared/Core/WorldPosition.hpp>
#include <VWShared/Terrain/LandSpot.hpp>

#include <algorithm>
#include <cmath>

namespace vw::client {
namespace {

static_assert(static_cast<std::size_t>(VWKeptRings) == KeptTile::kRings &&
              VWKeptPoints == KeptTile::kPoints * KeptTile::kPerSide);
static_assert(double{VW_KEPT_REACH_CELLS} ==
              KeptTile::cells_of(0) * static_cast<double>(KeptTile::kPerSide - 1) / 2);

/// A player who runs needs about one. After a jump everything is there in under two seconds,
/// and the widest ring in the first quarter of one.
constexpr std::size_t kTilesPerFrame = 16;

/// After this the widest picture repeats.
constexpr double kPeriodCells = KeptTile::cells_of(KeptTile::kRings - 1) * KeptTile::kPerSide;

static_assert(VWKeptTileGroup == 1 << (VWKeptTileLevels - 1));

id<MTLTexture> make_rings(id<MTLDevice> device, NSUInteger points, NSUInteger count, NSUInteger levels) {
    MTLTextureDescriptor* descriptor =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                           width:points
                                                          height:points
                                                       mipmapped:NO];
    descriptor.textureType = MTLTextureType2DArray;
    descriptor.arrayLength = count;
    descriptor.mipmapLevelCount = levels;
    descriptor.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite | MTLTextureUsagePixelFormatView;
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
    shares_ = make_rings(device_, points, VWKeptRings, 1);
    tiles_ = make_rings(device_, points, VWKeptTileRings, VWKeptTileLevels);
    for (NSUInteger level = 0; level < tile_levels_.size(); ++level) {
        tile_levels_[level] = [tiles_ newTextureViewWithPixelFormat:tiles_.pixelFormat
                                                        textureType:tiles_.textureType
                                                             levels:NSMakeRange(level, 1)
                                                             slices:NSMakeRange(0, VWKeptTileRings)];
    }
    ground_ = {};
}

bool KeptGroundPictures::update(id<MTLCommandBuffer> commands, const DrawnLand& land,
                                std::span<const PlacedPatch> placed, const Place& place, const Look& look) {
    if (points_ != look.points_per_tile) {
        begin_anew(look.points_per_tile);
    }
    move_to(place);
    if (patches_ != land.patches) {
        patches_ = land.patches;
        ground_.look_again();
    }
    const auto tiles = ground_.renew(kTilesPerFrame, [&](const globe::PieceId& piece) -> KeptGround::Source {
        const auto found = patches_.find(piece);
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
    [encoder setTextures:tile_levels_.data() withRange:NSMakeRange(VWKeptTextureTileLevels, tile_levels_.size())];
    [encoder setThreadgroupMemoryLength:sizeof(simd_float4) * VWKeptTileGroup * VWKeptTileGroup atIndex:0];
    for (const auto& tile : tiles) {
        make(encoder, tile, *std::ranges::find(placed, tile.piece(here_.patch), &PlacedPatch::id), place.ground_offset);
    }
    [encoder endEncoding];
    return false;
}

void KeptGroundPictures::move_to(const Place& place) {
    if (!(place.scene == scene_)) {
        // After a journey the pattern of the ground begins elsewhere.
        constexpr auto kSeenMetres = 0.01;
        const auto expected = scene_.moved_to(place.scene.origin()).begins();
        const auto& begins = place.scene.begins();
        if (std::hypot(begins.east - expected.east, begins.south - expected.south) > kSeenMetres) {
            ground_.forget();
        }
        scene_ = place.scene;
    }
    const auto spot = LandSpot::at(place.scene.at({place.eye.x, place.eye.y, place.eye.z}));
    ground_.move_to(spot);
    here_ = spot.piece;
    constexpr auto kCells = double{globe::PieceId::kCells};
    shown_.middle = {spot.column, spot.row};
    shown_.offset = {rest_of(here_.column * kCells, kPeriodCells), rest_of(here_.row * kCells, kPeriodCells)};
}

simd_float2 KeptGroundPictures::corner_of(const globe::PieceId& piece) const {
    if (piece.patch != here_.patch) {
        constexpr auto kOutOfReach = 1.0e6F;
        return {kOutOfReach, kOutOfReach};
    }
    const auto cells = [](std::uint32_t there, std::uint32_t here) {
        return static_cast<float>((std::int64_t{there} - std::int64_t{here}) * std::int64_t{globe::PieceId::kCells});
    };
    return {cells(piece.column, here_.column), cells(piece.row, here_.row)};
}

void KeptGroundPictures::make(id<MTLComputeCommandEncoder> encoder, const KeptTile& tile, const PlacedPatch& placed,
                              simd_float2 ground_offset) const {
    const auto points = static_cast<NSUInteger>(points_);
    constexpr NSUInteger kGroup = VWKeptTileGroup;
    const VWKeptTile made{
        .at = {static_cast<unsigned int>(tile.column() * points), static_cast<unsigned int>(tile.row() * points)},
        .ring = static_cast<unsigned int>(tile.ring),
        .cells_per_point = static_cast<float>(KeptTile::cells_of(tile.ring) / points_),
        .in_piece = {static_cast<float>(tile.x_in_piece()), static_cast<float>(tile.z_in_piece())},
        .ground_offset = ground_offset};
    [encoder setBuffer:placed.patch->points offset:0 atIndex:VWKeptBufferPoints];
    [encoder setBytes:&placed.piece length:sizeof(placed.piece) atIndex:VWKeptBufferPiece];
    [encoder setBytes:&made length:sizeof(made) atIndex:VWKeptBufferTile];
    [encoder dispatchThreadgroups:MTLSizeMake(points / kGroup, points / kGroup, 1)
            threadsPerThreadgroup:MTLSizeMake(kGroup, kGroup, 1)];
}

void KeptGroundPictures::bind(id<MTLRenderCommandEncoder> encoder) const {
    [encoder setFragmentTexture:shares_ atIndex:VWTextureIndexKeptShares];
    [encoder setFragmentTexture:tiles_ atIndex:VWTextureIndexKeptTiles];
    [encoder setFragmentBytes:&shown_ length:sizeof(shown_) atIndex:VWBufferIndexLand];
}

}  // namespace vw::client
