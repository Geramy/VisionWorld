#include <VWClient/Render/FarDepth.h>
#include <VWClient/Render/ShaderTypes.h>

#include "Clouds.h"

using namespace metal;

struct SkyFragment {
    float4 position [[position]];
    float2 clip;
    uint view [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex SkyFragment sky_vertex(uint id [[vertex_id]], ushort view [[amplification_id]]) {
    const float2 clip = float2((id << 1) & 2, id & 2) * 2.0 - 1.0;
    return {float4(clip, VW_FAR_DEPTH, 1.0), clip, view, 0, 0};
}

fragment float4 sky_fragment(SkyFragment in [[stage_in]], CloudPictures pictures,
                             constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constant auto& view = scene.views[in.view];
    const float4 world = view.world_from_clip * float4(in.clip, 0.5, 1.0);
    const float3 direction = normalize(world.xyz / world.w - view.eye_position);
    if (scene.metres_under_water > 0.0) {
        return float4(water_color(direction, scene.metres_under_water), 1.0);
    }
    return float4(cloudy_sky(view.eye_position, direction, scene.sun_direction, scene.clouds, pictures), 1.0);
}
