#include "KeptGround.h"
#include "LandPiece.h"

using namespace metal;

/// A height and its two slopes between four points of a piece; `place` is in cells from its corner.
static float3 land_at(const device VWLandVertex* points, float2 place) {
    const uint2 cell = min(uint2(place), uint2(VWLandPointsPerSide - 2));
    const float2 part = place - float2(cell);
    const device auto* corner = points + cell.y * VWLandPointsPerSide + cell.x;
    const auto read = [&](uint i) { return float3(corner[i].height, corner[i].rise_x, corner[i].rise_z); };
    return mix(mix(read(0), read(1), part.x),
               mix(read(VWLandPointsPerSide), read(VWLandPointsPerSide + 1), part.x), part.y);
}

/// One for each of VWKeptTileLevels.
using TileLevels = array<texture2d_array<float, access::write>, VWKeptTileLevels>;
using TilePoints = float4[VWKeptTileGroup][VWKeptTileGroup];

/// Writes the smaller versions of a group of points: the averages of 2 x 2, 4 x 4 and 8 x 8 of them.
static void write_smaller(TileLevels levels, threadgroup const TilePoints& points, uint2 in_group, uint2 at, uint ring) {
    for (uint level = 1; level < VWKeptTileLevels; ++level) {
        const uint wide = 1u << level;
        if (any(in_group % wide != 0)) {
            return;
        }
        float4 sum = 0.0;
        for (uint i = 0; i < wide * wide; ++i) {
            sum += points[in_group.y + i / wide][in_group.x + i % wide];
        }
        levels[level].write(sum / float(wide * wide), at >> level, ring);
    }
}

/// Works out one tile of the ground; see KeptGroundPictures.
kernel void keep_ground(uint2 point [[thread_position_in_grid]], uint2 in_group [[thread_position_in_threadgroup]],
                        threadgroup TilePoints& points_here [[threadgroup(0)]], GroundTextures textures,
                        const device VWLandVertex* points [[buffer(VWKeptBufferPoints)]],
                        constant VWLandPiece& piece [[buffer(VWKeptBufferPiece)]],
                        constant VWKeptTile& tile [[buffer(VWKeptBufferTile)]],
                        texture2d_array<float, access::write> shares [[texture(VWTextureIndexKeptShares)]],
                        TileLevels tiles [[texture(VWKeptTextureTileLevels)]]) {
    const float2 cells = tile.in_piece + (float2(point) + 0.5) * tile.cells_per_point;
    const float3 land = land_at(points, cells);
    const PiecePoint lies = piece_point(piece, cells / float(VWLandPointsPerSide - 1), land.x, land.yz);
    const float3 offset(tile.ground_offset.x, 0.0, tile.ground_offset.y);
    const uint2 at = tile.at + point;
    shares.write(ground_shares(textures.noise, (lies.world + offset).xz, land.x - piece.sea_height, lies.normal.y),
                 at, tile.ring);
    if (tile.ring < VWKeptTileRings) {
        // Pixels read the picture softly, so it is made sharp.
        const float width = tile.cells_per_point * piece.metres_apart / kGroundSoftness;
        const GroundPlace here{lies.world, offset, float3(width, 0, 0), float3(0, 0, width)};
        const GroundSheet sheet = ground_sheet(textures, here, kKeptLevel, float3(1, 0, 0), float3(0, 0, 1));
        const float4 look = float4(read_stored(textures, VWGroundWide, sheet.spot, sheet.patches));
        points_here[in_group.y][in_group.x] = look;
        tiles[0].write(look, at, tile.ring);
        threadgroup_barrier(mem_flags::mem_threadgroup);
        write_smaller(tiles, points_here, in_group, at, tile.ring);
    }
}

/// Trial: everything about the ground but its light, as it looks from so far away that a point is as large as a pixel.
kernel void finish_ground(uint2 point [[thread_position_in_grid]], GroundTextures textures,
                          const device VWLandVertex* points [[buffer(VWKeptBufferPoints)]],
                          constant VWLandPiece& piece [[buffer(VWKeptBufferPiece)]],
                          constant VWKeptTile& tile [[buffer(VWKeptBufferTile)]],
                          texture2d_array<float, access::write> colors [[texture(VWTextureIndexFinishedColors)]],
                          texture2d_array<float, access::write> leans [[texture(VWTextureIndexFinishedLeans)]]) {
    const float2 cells = tile.in_piece + (float2(point) + 0.5) * tile.cells_per_point;
    const float3 land = land_at(points, cells);
    const PiecePoint lies = piece_point(piece, cells / float(VWLandPointsPerSide - 1), land.x, land.yz);
    const float3 offset(tile.ground_offset.x, 0.0, tile.ground_offset.y);
    const float height = land.x - piece.sea_height;
    const float width = tile.cells_per_point * piece.metres_apart / kGroundSoftness;
    const GroundPlace here{lies.world, offset, float3(width, 0, 0), float3(0, 0, width)};
    const half4 shares = half4(ground_shares(textures.noise, (lies.world + offset).xz, height, lies.normal.y));
    const auto ground = ground_pile<SoftGround>(textures, shares, lies_in_snow(height), {}, here, lies.normal, exp2(float(tile.ring))).mixed();
    colors.write(float4(float3(ground.color) * 0.5, 1.0), tile.at + point, tile.ring);
    leans.write(float4(float3(ground.normal) * 0.25 + 0.5, 1.0), tile.at + point, tile.ring);
}
