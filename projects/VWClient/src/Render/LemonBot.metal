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
    uint expression [[flat]];
    uint view [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

namespace {

struct Part {
    float3 centre;
    float3 half_size;
    float3 color;
    float radius;
};

constant Part parts[] = {
    {{ 0.00, 0.97, 0.00}, {0.26, 0.30, 0.17}, {0.96, 0.86, 0.62}, 0.10},
    {{ 0.00, 1.49, 0.00}, {0.26, 0.21, 0.18}, {0.99, 0.80, 0.16}, 0.10},
    {{-0.32, 0.97, 0.00}, {0.085, 0.24, 0.10}, {0.91, 0.82, 0.58}, 0.073},
    {{ 0.32, 0.97, 0.00}, {0.085, 0.24, 0.10}, {0.91, 0.82, 0.58}, 0.073},
    {{-0.13, 0.34, 0.00}, {0.10, 0.34, 0.13}, {0.91, 0.82, 0.58}, 0.085},
    {{ 0.13, 0.34, 0.00}, {0.10, 0.34, 0.13}, {0.91, 0.82, 0.58}, 0.085},
    {{ 0.00, 1.50,-0.17}, {0.20, 0.115, 0.025}, {0.022, 0.055, 0.047}, 0.020},
    {{ 0.00, 1.695, 0.01}, {0.025, 0.034, 0.026}, {0.20, 0.45, 0.11}, 0.021},
    {{ 0.045, 1.72, 0.01}, {0.093, 0.029, 0.03}, {0.31, 0.65, 0.15}, 0.027},
};

static_assert(sizeof(parts) / sizeof(Part) == VWLemonBotParts);

float3 turned(float3 point, float yaw) {
    return float3(point.x * cos(yaw) + point.z * sin(yaw), point.y,
                  point.z * cos(yaw) - point.x * sin(yaw));
}

// Visor terminal
// Tiny 3 x 5 glyphs, top row first. The header follows the private conversation phase.
// The scrolling hex and prompts are decorative, never player text or diagnostic data.
constant ushort glyphs[] = {
    075557, 026227, 071747, 071717, 055711, 074717, 074757, 071111,
    075757, 075717, 025755, 065656, 074447, 065556, 074647, 074644,
    055755, 072227, 055655, 057775, 075557, 065655, 072222, 055552, 042124
};

float3 terminal(float2 place, float time, uint phase, float3 background) {
    // The front of the head faces negative Z. Read from the viewer's upper left.
    const float2 grid = (1.0 - place) * float2(36, 21) - float2(6, 4);
    if (any(grid < 0.0) || grid.x >= 60.0 || grid.y >= 34.0) { return background; }
    const uint column = uint(grid.x) / 4;
    const uint x = uint(grid.x) % 4;
    uint y = uint(grid.y);
    uint index;
    float3 ink = float3(1.0, 0.82, 0.30);
    if (y < 7) {
        constexpr uint titles[][5] = {{21, 14, 10, 13, 0}, {22, 16, 17, 19, 18}, {23, 20, 17, 12, 14}};
        const uint title = phase == 5 ? 0 : phase == 2 ? 1 : 2;
        if (column == 0) { index = 24; }
        else if (column >= 2 && column < (title == 0 ? 6u : 7u)) { index = titles[title][column - 2]; }
        else if (column == 8 && fract(time * 1.6) < 0.65 && y == 4) { return ink; }
        else { return background; }
    } else {
        const float scroll = time * 11.0;
        const uint line = (y - 7 + uint(scroll)) / 7;
        y = (y - 7 + uint(scroll)) % 7;
        const uint seed = line * 1664525u + 1013904223u;
        if (column == 1 || column == 6 || column >= 10 + (seed >> 12) % 6) { return background; }
        index = column == 0 ? 24 : ((seed ^ (column * 2654435761u)) >> ((column * 7) % 27)) & 15u;
        ink = mix(float3(0.14, 0.52, 0.42), float3(0.52, 1.0, 0.77), grid.y / 34.0);
    }
    if (x >= 3 || y >= 5) { return background; }
    return (glyphs[index] & (1u << (14 - 3 * y - x))) ? ink : background;
}

}  // namespace

vertex BotFragment lemon_bot_vertex(uint id [[vertex_id]], uint instance [[instance_id]],
                                    ushort view [[amplification_id]],
                                    constant VWAvatar* avatars [[buffer(VWBufferIndexAvatars)]],
                                    constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constexpr float2 corners[] = {{-1,-1}, {1,-1}, {-1,1}, {-1,1}, {1,-1}, {1,1}};
    constexpr uint tiles = VWLemonBotTiles;
    constexpr uint face_vertices = 6 * tiles * tiles;
    const uint part = id / (6 * face_vertices);
    const uint face = id / face_vertices % 6;
    const uint tile = id / 6 % (tiles * tiles);
    const uint axis = face / 2;
    const float side = face % 2 == 0 ? -1.0 : 1.0;
    const float2 local = (float2(tile % tiles, tile / tiles) * 2.0 + corners[id % 6] + 1.0) / float(tiles) - 1.0;
    float3 shape = 0.0;
    shape[axis] = side;
    shape[(axis + 1) % 3] = local.x;
    shape[(axis + 2) % 3] = local.y * side;
    constant auto& shell = parts[part];
    constant auto& avatar = avatars[instance];
    const float3 box = shape * shell.half_size;
    const float3 inner = shell.half_size - shell.radius;
    const float3 middle = clamp(box, -inner, inner);
    const float3 normal = normalize(box - middle);
    float3 point = shell.centre + middle + shell.radius * normal;
    float head_yaw = 0.0;
    if (part == 1 || part >= 6) {
        const float time = scene.time_seconds;
        switch (avatar.lemon_expression & 255u) {
        case 1: head_yaw = 0.08; break;
        case 2: head_yaw = 0.10 * sin(time * 2.4); break;
        case 3: head_yaw = 0.07 * sin(time * 4.1); break;
        default: head_yaw = 0.035 * sin(time * 1.3); break;
        }
        point = turned(point, head_yaw);
    }
    const float3 world = avatar.position + turned(point, avatar.yaw) * avatar.scale;
    return {scene.views[view].projection_from_world * float4(world, 1.0), world,
            turned(normal, avatar.yaw + head_yaw), local, part, face,
            avatar.lemon_expression, view, 0, 0};
}

fragment float4 lemon_bot_fragment(BotFragment in [[stage_in]],
                                    constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    float3 color = parts[in.part].color;
    // The front of the visor has two lit eyes and the chest has a yellow lemon with a leaf.
    if (in.face == 4) {
        const float2 place = float2(in.local.x, -in.local.y);
        if (in.part == 6) {
            const float time = scene.time_seconds;
            const uint expression = in.expression & 255u;
            if (expression == 1) {
                const float level = float((in.expression >> 8) & 255u) / 255.0;
                const float bar = abs(round(place.x * 5.0));
                const float tall = 0.075 + level * (0.80 - bar * 0.13);
                if (bar <= 3.0 && abs(fract(place.x * 5.0 + 0.5) - 0.5) < 0.27 &&
                    abs(place.y) < tall) { color = float3(0.52, 1.0, 0.77); }
            } else if (expression == 2 || expression == 5 || expression == 6) {
                color = terminal(place, time, expression, color);
            } else {
                const float blink = smoothstep(0.0, 0.20, abs(fmod(time, 4.9) - 4.7));
                const float eye_height = 0.22 * mix(0.17, 1.0, blink);
                const float2 lens = float2((abs(place.x) - 0.43) / 0.18,
                                           (place.y - 0.12) / eye_height);
                const float mouth = expression == 3 ? 0.14 + 0.10 * (1.0 + sin(time * 16.0)) : 0.052;
                if (length(lens) < 1.0 ||
                    length(float2(place.x / 0.25, (place.y + 0.46) / mouth)) < 1.0) {
                    color = float3(0.73, 0.96, 0.68);
                }
            }
        } else if (in.part == 0) {
            if (length((place - float2(0.0, 0.37)) * float2(4.0, 6.0)) < 1.0) {
                color = float3(0.94, 0.55, 0.04);
            } else if (length((place - float2(0.10, 0.55)) * float2(8.0, 12.0)) < 1.0) {
                color = float3(0.20, 0.66, 0.17);
            }
        }
    }
    const float light = sunlight_at(in.world, scene.sun_direction, scene.clouds);
    color *= daylight(in.normal, scene.sun_direction, light);
    return float4(through_air(color, in.world - scene.views[in.view].eye_position, scene.sun_direction), 1.0);
}
