#include "KeptGround.h"

using namespace metal;

/// A height and its two slopes between four points of a chunk; `place` is in metres from its corner.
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
                        const device VWLandVertex* points [[buffer(VWBufferIndexVertices)]],
                        constant VWKeptTile& tile [[buffer(VWBufferIndexLand)]],
                        texture2d_array<float, access::write> shares [[texture(VWTextureIndexKeptShares)]],
                        texture2d_array<float, access::write> tiles [[texture(VWTextureIndexKeptTiles)]]) {
    const float2 metres = (float2(point) + 0.5) * tile.metres_per_point;
    const float3 land = land_at(points, tile.in_chunk + metres);
    const float upright = normalize(float3(-land.y, 1.0, -land.z)).y;
    const float2 place = tile.place + metres;
    const uint2 at = tile.at + point;
    shares.write(ground_shares(textures.noise, place, land.x - tile.sea_height, upright), at, tile.ring);
    if (tile.ring < VWKeptTileRings) {
        // Pixels read the picture softly, so it is made sharp.
        const float width = tile.metres_per_point / kGroundSoftness;
        const GroundPlace here{float3(place.x, 0.0, place.y), 0.0, float3(width, 0, 0), float3(0, 0, width)};
        const GroundSheet sheet = ground_sheet(textures, here, kKeptLevel, float3(1, 0, 0), float3(0, 0, 1));
        tiles.write(read_stored(textures, VWGroundWide, sheet.spot, sheet.patches), at, tile.ring);
    }
}
