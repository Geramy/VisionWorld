#include <VWClient/Render/ShaderTypes.h>

#include "Clouds.h"
#include "Ground.h"

using namespace metal;

struct TerrainFragment {
    float4 position [[position]];
    float3 world;
    float3 normal;
    /// Clouds are so wide that each corner of a triangle can have its own value.
    float sunlight;
    uint view [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex TerrainFragment terrain_vertex(uint id [[vertex_id]], ushort view [[amplification_id]],
                                      const device VWTerrainVertex* vertices [[buffer(VWBufferIndexVertices)]],
                                      constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const device auto& in = vertices[id];
    return {scene.views[view].projection_from_world * float4(in.position, 1.0),
            in.position, in.normal,
            sunlight_at(in.position, scene.sun_direction, scene.clouds), view, 0, 0};
}

fragment float4 terrain_fragment(TerrainFragment in [[stage_in]], GroundTextures textures,
                                 constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const float3 from_eye = in.world - scene.views[in.view].eye_position;
    const auto ground = ground_surface(textures, scene, in.world, dfdx(in.world), dfdy(in.world),
                                       normalize(in.normal), length(from_eye));
    const float3 color = ground.color * daylight(ground.normal, scene.sun_direction, in.sunlight);
    return float4(through_air(color, from_eye, scene.sun_direction), 1.0);
}
