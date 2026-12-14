#include <VWClient/Render/ShaderTypes.h>

#include "Clouds.h"

using namespace metal;

struct BotFragment {
    float4 position [[position]];
    float3 world;
    float3 normal;
    float2 local;
    uint part [[flat]];
    uint face [[flat]];
    uint view [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

namespace {

struct Part {
    float3 centre;
    float3 half_size;
    float3 color;
};

constant Part parts[] = {
    {{ 0.00, 1.01, 0.00}, {0.25, 0.30, 0.16}, {0.25, 0.34, 0.32}},
    {{ 0.00, 1.51, 0.00}, {0.23, 0.20, 0.17}, {0.47, 0.58, 0.52}},
    {{-0.34, 0.99, 0.00}, {0.08, 0.26, 0.09}, {0.38, 0.49, 0.43}},
    {{ 0.34, 0.99, 0.00}, {0.08, 0.26, 0.09}, {0.38, 0.49, 0.43}},
    {{-0.14, 0.35, 0.00}, {0.09, 0.36, 0.12}, {0.25, 0.34, 0.32}},
    {{ 0.14, 0.35, 0.00}, {0.09, 0.36, 0.12}, {0.25, 0.34, 0.32}},
    {{ 0.00, 1.54,-0.17}, {0.19, 0.10, 0.01}, {0.014, 0.035, 0.027}},
};

static_assert(sizeof(parts) / sizeof(Part) == VWLemonBotParts);

float3 turned(float3 point, float yaw) {
    return float3(point.x * cos(yaw) + point.z * sin(yaw), point.y,
                  point.z * cos(yaw) - point.x * sin(yaw));
}

}  // namespace

vertex BotFragment lemon_bot_vertex(uint id [[vertex_id]], uint instance [[instance_id]],
                                    ushort view [[amplification_id]],
                                    constant VWAvatar* avatars [[buffer(VWBufferIndexAvatars)]],
                                    constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constexpr float2 corners[] = {{-1,-1}, {1,-1}, {-1,1}, {-1,1}, {1,-1}, {1,1}};
    const uint part = id / 36;
    const uint face = id / 6 % 6;
    const uint axis = face / 2;
    const float side = face % 2 == 0 ? -1.0 : 1.0;
    const float2 local = corners[id % 6];
    float3 normal = 0.0;
    normal[axis] = side;
    float3 shape = normal;
    shape[(axis + 1) % 3] = local.x;
    shape[(axis + 2) % 3] = local.y * side;
    constant auto& box = parts[part];
    constant auto& avatar = avatars[instance];
    const float3 world = avatar.position +
        turned(box.centre + shape * box.half_size, avatar.yaw) * avatar.scale;
    return {scene.views[view].projection_from_world * float4(world, 1.0),
            world, turned(normal, avatar.yaw), local, part, face, view, 0, 0};
}

fragment float4 lemon_bot_fragment(BotFragment in [[stage_in]],
                                    constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    float3 color = parts[in.part].color;
    // The front of the visor has two lit eyes and the chest has a yellow lemon with a leaf.
    if (in.face == 4) {
        const float2 place = float2(in.local.x, -in.local.y);
        if (in.part == 6 && length((float2(abs(place.x), place.y) - float2(0.43, 0.0)) *
                                   float2(5.0, 2.6)) < 1.0) {
            color = float3(0.55, 0.93, 0.55);
        } else if (in.part == 0) {
            if (length((place - float2(0.0, 0.37)) * float2(4.0, 6.0)) < 1.0) {
                color = float3(0.94, 0.70, 0.08);
            } else if (length((place - float2(0.10, 0.55)) * float2(8.0, 12.0)) < 1.0) {
                color = float3(0.20, 0.66, 0.17);
            }
        }
    }
    const float light = sunlight_at(in.world, scene.sun_direction, scene.clouds);
    color *= daylight(in.normal, scene.sun_direction, light);
    return float4(through_air(color, in.world - scene.views[in.view].eye_position, scene.sun_direction), 1.0);
}
