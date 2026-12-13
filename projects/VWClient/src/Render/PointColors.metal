#include "PersonPoint.h"

using namespace metal;

/// See PointColors.
kernel void point_colors(uint id [[thread_position_in_grid]],
                         const device VWPersonPoint* points [[buffer(0)]],
                         constant VWPersonSurface* surfaces [[buffer(1)]],
                         constant uint& count [[buffer(2)]],
                         device float4* seen [[buffer(3)]],
                         PersonTextures textures) {
    if (id >= count) {
        return;
    }
    const device auto& point = points[id];
    constant auto& surface = surfaces[point.surface];
    const float3 tint = is_marked(surface) ? float3(1.0) : float3(point.tint[0], point.tint[1], point.tint[2]) / 255.0;
    seen[id] = float4(tint * tint, 1.0) *
               blurred(textures, surface.color, float2(point.uv[0], point.uv[1]) / 65535.0);
}
