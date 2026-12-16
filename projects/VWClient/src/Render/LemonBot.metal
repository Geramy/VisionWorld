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

constant float3 shellColor = {0.76, 0.72, 0.65};
constant float3 graphite = {0.13, 0.15, 0.17};
constant float3 rubber = {0.04, 0.05, 0.06};
constant float3 steel = {0.32, 0.35, 0.36};
constant float3 mint = {0.28, 0.93, 0.75};

// The axle, tires and wheel covers stay level while the display tilts toward the player.
constant Part parts[] = {
    {{0,.255,0}, {.40,.185,.303}, graphite,.069},
    {{0,.437,0}, {.32,.035,.22}, steel,.031},
    {{0,.653,0}, {.105,.21,.077}, graphite,.039},
    {{0,.505,0}, {.15,.052,.053}, steel,.049},
    {{0,.30,-.304}, {.16,.034,.008}, {.20,.50,.49},.007},
    {{-.41,.203,0}, {.094,.203,.203}, rubber,.024},
    {{ .41,.203,0}, {.094,.203,.203}, rubber,.024},
    {{-.503,.203,0}, {.013,.124,.124}, steel,.009},
    {{ .503,.203,0}, {.013,.124,.124}, steel,.009},
    {{-.41,.416,0}, {.107,.038,.218}, shellColor,.034},
    {{ .41,.416,0}, {.107,.038,.218}, shellColor,.034},
    {{0,1.087,0}, {.58,.352,.079}, shellColor,.052},
    {{0,1.118,-.078}, {.537,.279,.016}, rubber,.015},
    {{0,1.118,-.095}, {.513,.256,.006}, {.018,.065,.093},.005},
    {{-.411,.793,-.088}, {.036,.036,.024}, graphite,.021},
    {{-.302,.793,-.081}, {.012,.012,.008}, mint,.007},
    {{-.249,.793,-.081}, {.009,.009,.007}, steel,.006},
    {{ .408,.793,-.081}, {.077,.024,.006}, shellColor,.005},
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

// Pixel lettering and live level display use the same face state as the voice controls.
float3 instrument(float2 uv, float time, uint phase, float level) {
    const bool listening = phase == 1;
    const bool speaking = phase == 3;
    const float3 ink = speaking ? float3(.32,.79,1) : mint;
    const float3 bg = float3(.016,.074,.108);
    float3 color = bg;
    if (uv.y < .21) {
        if (length((uv - float2(.065,.12)) * float2(2,1)) < .035) { return ink; }
        // L I S T E N I N G / S P E A K I N G / R E A D Y
        constexpr ushort labels[][9] = {
            {065655,074647,025755,065556,055722,0,0,0,0},
            {044447,072227,074717,072222,074647,057775,072227,057775,074557},
            {074717,075744,074647,025755,055655,072227,057775,074557,0}
        };
        const float2 pixel = (uv - float2(.107,.069)) * float2(96,48);
        if (all(pixel >= 0) && pixel.x < 36 && pixel.y < 5) {
            const uint x = uint(pixel.x) % 4;
            const uint letter = labels[listening ? 1 : speaking ? 2 : 0][uint(pixel.x) / 4];
            if (x < 3 && (letter & (1u << (14 - 3 * uint(pixel.y) - x)))) { color = ink; }
        }
        if (uv.x > .76 && uv.x < .956 && abs(uv.y - .12) < .009 && fract(uv.x * 55) < .48) {
            color = ink * .68;
        }
    }
    const float energy = listening ? level : speaking ? .58 + .27 * sin(time * 12) : .038;
    if (uv.x > .04 && uv.x < .96 && uv.y >= .21 && uv.y <= .82) {
        const float2 grid = fract((uv - float2(.04,.21)) * float2(20,10));
        if (grid.x < .026 || grid.y < .026) { color = float3(.04,.22,.25); }
        const float bar = floor(uv.x * 72);
        const float pulse = abs(sin(bar * .37 - time * 3.9) * cos(bar * .13 + time * 2.3));
        const float height = .009 + energy * (.037 + .235 * pulse);
        if (abs(uv.y - .515) < height && fract(uv.x * 72) < .72) { color = ink; }
    }
    if (abs(uv.y - .907) < .026 && uv.x > .044 && uv.x < .66 && fract(uv.x * 26) < .82) {
        color = uv.x < .08 + energy * .58 ? ink : float3(.09,.25,.29);
    }
    if (uv.x > .76 && uv.x < .956 && (abs(uv.y - .908) < .004 ||
        (abs(uv.y - .908) < .019 && fract(uv.x * 30) < .08))) { color = float3(.64,.78,.81); }
    return color;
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
    float3 normal = normalize(box - middle);
    float3 point = shell.centre + middle + shell.radius * normal;
    if (part >= 5 && part <= 8) {
        // Project the tiled box onto a cylinder along the axle.
        float2 rim = shape.yz;
        float extent = max(abs(rim.x), abs(rim.y));
        rim /= max(length(rim), 0.001);
        point.yz = shell.centre.yz + rim * extent * shell.half_size.y;
        normal = axis == 0 ? float3(side, 0, 0) : float3(0, rim);
    }
    if (part >= 11) {
        const float tilt = 0.205 + 0.017 * sin(scene.time_seconds * 1.7);
        const float2x2 pitch = float2x2(cos(tilt), sin(tilt), -sin(tilt), cos(tilt));
        const float2 hinge = float2(1.087, 0);
        point.yz = hinge + pitch * (point.yz - hinge);
        normal.yz = pitch * normal.yz;
    }
    const float3 world = avatar.position + turned(point, avatar.yaw) * avatar.scale;
    return {scene.views[view].projection_from_world * float4(world, 1.0), world,
            turned(normal, avatar.yaw), local, part, face,
            avatar.lemon_expression, view, 0, 0};
}

fragment float4 lemon_bot_fragment(BotFragment in [[stage_in]],
                                    constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    float3 color = parts[in.part].color;
    if (in.face == 4 && in.part == 13) {
        const float2 uv = (1.0 + float2(-in.local.x, in.local.y)) * 0.5;
        const float time = scene.time_seconds;
        const uint phase = in.expression & 255u;
        if (phase == 2 || phase == 5 || phase == 6) {
            color = terminal(float2(in.local.x, -in.local.y), time, phase, color);
        } else {
            const float level = float((in.expression >> 8) & 255u) / 255.0;
            color = instrument(uv, time, phase, level);
        }
        return float4(color, 1);
    }
    if (in.face == 4 && in.part == 17 && abs(in.local.x) < 0.94 &&
        abs(fract(in.local.y * 1.5 + 0.5) - 0.5) < 0.22) { color = rubber; }
    const float light = sunlight_at(in.world, scene.sun_direction, scene.clouds);
    color *= daylight(in.normal, scene.sun_direction, light);
    return float4(through_air(color, in.world - scene.views[in.view].eye_position, scene.sun_direction), 1.0);
}
