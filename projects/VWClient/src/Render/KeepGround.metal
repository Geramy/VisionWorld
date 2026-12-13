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

/// Works out one tile of the ground; see KeptGroundPictures.
kernel void keep_ground(uint2 point [[thread_position_in_grid]], GroundTextures textures,
                        const device VWLandVertex* points [[buffer(VWKeptBufferPoints)]],
                        constant VWLandPiece& piece [[buffer(VWKeptBufferPiece)]],
                        constant VWKeptTile& tile [[buffer(VWKeptBufferTile)]],
                        texture2d_array<float, access::write> shares [[texture(VWTextureIndexKeptShares)]],
                        texture2d_array<float, access::write> tiles [[texture(VWTextureIndexKeptTiles)]]) {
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
        tiles.write(float4(read_stored(textures, VWGroundWide, sheet.spot, sheet.patches)), at, tile.ring);
    }
}
