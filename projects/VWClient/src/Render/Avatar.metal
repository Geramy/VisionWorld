#include <VWClient/Render/ShaderTypes.h>

#include "Clouds.h"
#include "ShadowOnce.h"

using namespace metal;

struct AvatarFragment {
    float4 position [[position]];
    float3 world;
    float3 normal;
    /// Where the point is on the figure at rest, which decides what it is made of.
    float3 rest;
    float arm;
    uint look [[flat]];
    /// From 1, solid, to 0 for someone who stands where the viewer is.
    float presence [[flat]];
    float sunlight [[flat]];
    uint view [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

constant float kHipHeight = 0.90;
constant float kKneeHeight = 0.49;
constant float kShoulderHeight = 1.385;
constant float kElbowHeight = 1.11;

/// Turns what hangs from a joint at `height` forwards and up.
static void bend(thread float3& point, thread float3& normal, float height, float angle) {
    const float c = cos(angle);
    const float s = sin(angle);
    const float2x2 turn = float2x2(float2(c, s), float2(-s, c));
    point.yz = turn * (point.yz - float2(height, 0.0)) + float2(height, 0.0);
    normal.yz = turn * normal.yz;
}

/// Swings arms against legs, with knees that fold as a foot comes forward.
static void walk(thread float3& point, thread float3& normal, float leg, float arm, float stride,
                 float speed, float time) {
    const float3 rest = point;
    const float effort = saturate(speed / 1.2);
    const float running = smoothstep(2.0, 4.5, speed);
    const float phase = stride + (rest.x > 0.0 ? 0.0 : M_PI_F);

    const float knee = effort * mix(0.55, 1.2, running) * saturate(0.25 + 0.75 * cos(phase));
    bend(point, normal, kKneeHeight, -knee * leg * (1 - smoothstep(kKneeHeight - 0.06, kKneeHeight + 0.06, rest.y)));
    bend(point, normal, kHipHeight, effort * mix(0.42, 0.75, running) * sin(phase) * leg);

    const float elbow = mix(0.12 + 0.2 * effort, 1.3, running);
    bend(point, normal, kElbowHeight, elbow * arm * (1 - smoothstep(kElbowHeight - 0.06, kElbowHeight + 0.06, rest.y)));
    const float idle = 0.025 * sin(time * 1.6);
    bend(point, normal, kShoulderHeight, (idle - effort * mix(0.4, 0.7, running) * sin(phase)) * arm);

    // Breathing lifts the chest; each step lifts the whole body.
    point.y += 0.004 * sin(time * 1.6) * smoothstep(0.9, 1.4, rest.y);
    point.y += effort * mix(0.02, 0.05, running) * (cos(2.0 * stride) - 1.0) * 0.5;
}

static float3 turned(float3 v, float yaw) {
    const float c = cos(yaw);
    const float s = sin(yaw);
    return float3(v.x * c + v.z * s, v.y, v.z * c - v.x * s);
}

vertex AvatarFragment avatar_vertex(uint id [[vertex_id]], uint instance [[instance_id]],
                                    ushort view [[amplification_id]],
                                    const device VWFigureVertex* vertices [[buffer(VWBufferIndexVertices)]],
                                    constant VWAvatar* avatars [[buffer(VWBufferIndexAvatars)]],
                                    constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const device auto& in = vertices[id];
    constant auto& avatar = avatars[instance];
    float3 point = in.position;
    float3 normal = in.normal;
    walk(point, normal, in.leg, in.arm, avatar.stride, avatar.speed,
         scene.time_seconds + float(avatar.look % 64));

    const float3 world = avatar.position + turned(point, avatar.yaw) * avatar.scale;
    // Nobody wants to look at the inside of a head.
    const float apart = distance(avatar.position.xz, scene.views[0].eye_position.xz) / avatar.scale;
    const float presence = step(0.2, apart);
    return {scene.views[view].projection_from_world * float4(world, 1.0),
            world, turned(normal, avatar.yaw), in.position, in.arm, avatar.look, presence,
            sunlight_at(avatar.position, scene.sun_direction, scene.clouds), view, 0, 0};
}

/// 1 on the side of `edge` where `value` is larger, with a smooth pixel between.
static float above(float value, float edge) {
    const float width = max(fwidth(value), 1e-4);
    return smoothstep(-width, width, value - edge);
}

struct Surface {
    float3 color;
    float shine;
};

static Surface surface_at(float3 rest, float arm, uint look) {
    constexpr float3 shirts[] = {{0.72, 0.16, 0.12}, {0.08, 0.30, 0.52}, {0.82, 0.52, 0.10},
                                 {0.10, 0.42, 0.30}, {0.46, 0.18, 0.46}, {0.78, 0.74, 0.66},
                                 {0.05, 0.42, 0.48}, {0.80, 0.34, 0.28}};
    constexpr float3 trousers[] = {{0.05, 0.07, 0.13}, {0.20, 0.16, 0.11}, {0.10, 0.11, 0.12},
                                   {0.24, 0.25, 0.22}};
    constexpr float3 skins[] = {{0.78, 0.50, 0.36}, {0.60, 0.35, 0.22}, {0.36, 0.19, 0.11},
                                {0.18, 0.09, 0.055}};
    constexpr float3 hairs[] = {{0.020, 0.014, 0.010}, {0.10, 0.045, 0.018}, {0.36, 0.20, 0.07},
                                {0.30, 0.28, 0.26}};
    const float3 skin = skins[(look >> 5) % 4];
    const float side = abs(rest.x);

    // Hair leaves the face free, and reaches down over the ears to the neck.
    const float hairline = 1.625 - rest.z * 0.75 - side * 0.30;
    float3 color = mix(skin, hairs[(look >> 7) % 4], above(rest.y, hairline));
    const float shirt_top = 1.468 + min(rest.z, 0.0) * 0.45;
    color = mix(shirts[look % 8], color, above(rest.y, shirt_top));
    // Short sleeves.
    color = mix(color, skin, step(0.5, arm) * above(-rest.y, -1.16));
    color = mix(color, trousers[(look >> 3) % 4], step(arm, 0.5) * above(-rest.y, -0.955));
    const float shoe = step(arm, 0.5) * above(-rest.y, -0.105);
    color = mix(color, float3(0.62, 0.60, 0.56), shoe);
    color = mix(color, float3(0.10, 0.10, 0.10), shoe * above(-rest.y, -0.025));

    const float front = step(rest.z, -0.06);
    const float eye = front * (1.0 - above(length((float2(side, rest.y) - float2(0.040, VW_FIGURE_EYE_HEIGHT)) /
                                                  float2(0.0115, 0.0165)), 1.0));
    return {mix(color, float3(0.012), eye), mix(0.05, 0.6, eye)};
}

/// Leaves out a growing share of the pixels, spread evenly.
static bool is_left_out(float2 pixel, float presence) {
    const float spread = fract(52.9829189 * fract(dot(pixel, float2(0.06711056, 0.00583715))));
    return presence <= spread;
}

fragment float4 avatar_fragment(AvatarFragment in [[stage_in]],
                                constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    if (is_left_out(in.position.xy, in.presence)) {
        discard_fragment();
    }
    const float3 sun = scene.sun_direction;
    const float3 from_eye = in.world - scene.views[in.view].eye_position;
    const float3 to_eye = -normalize(from_eye);
    const float3 normal = normalize(in.normal);
    const Surface surface = surface_at(in.rest, in.arm, in.look);

    // Grass sends a little warm light back up, and cloth glows at its edges.
    const float3 from_ground = float3(0.10, 0.11, 0.05) * (0.5 - 0.5 * normal.y);
    const float edge = pow(1.0 - saturate(dot(normal, to_eye)), 4.0);
    float3 color = surface.color * (daylight(normal, sun, in.sunlight) + from_ground);
    color += float3(0.30, 0.38, 0.50) * edge * 0.25;
    color += pow(saturate(dot(normal, normalize(sun + to_eye))), 48.0) * surface.shine * in.sunlight;
    return float4(through_air(color, from_eye, sun), 1.0);
}

struct ShadowFragment {
    float4 position [[position]];
    /// Across the shadow and along it away from the feet, for a life-size figure.
    float2 place;
    /// How much of it the air leaves.
    half clear;
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

/// How far the shadow reaches around the feet, and to both sides of where the feet and the head throw it.
constant float kContactReach = 0.36;
constant float kFeetReach = 0.22;
constant float kHeadReach = 0.34;

static float shadow_length(float3 sun) {
    return 1.65 * length(sun.xz) / sun.y;
}

/// Half the width and the place of one of VWSpotBands + 1 lines that enclose all that is not clear: two halves of an
/// octagon and what lies between them. Pixels beside it would cost as much and change nothing.
static float2 shadow_outline(uint line, float end) {
    const float corner = tan(M_PI_F / 8.0);
    const float neck = 0.27;
    if (end < 2.0 * neck) {
        return {kContactReach, mix(-kContactReach, end + kContactReach, float(line) / VWSpotBands)};
    }
    switch (line) {
        case 0: return {kContactReach * corner, -kContactReach};
        case 1: return {kContactReach, -kContactReach * corner};
        case 2: return {kContactReach, kContactReach * corner};
        case 3: return {mix(kFeetReach, kHeadReach, neck / end) + 0.002, neck};
        case 4: return {kHeadReach, end};
        case 5: return {kHeadReach, end + kHeadReach * corner};
        default: return {kHeadReach * corner, end + kHeadReach};
    }
}

vertex ShadowFragment avatar_shadow_vertex(uint id [[vertex_id]], uint instance [[instance_id]],
                                           ushort view [[amplification_id]],
                                           constant VWAvatar* avatars [[buffer(VWBufferIndexAvatars)]],
                                           constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constexpr float2 corners[] = {{-1, 0}, {-1, 1}, {1, 0}, {1, 0}, {-1, 1}, {1, 1}};
    constant auto& avatar = avatars[instance];
    const float2 away = -normalize(scene.sun_direction.xz);
    const float2 corner = corners[id % 6];
    const float2 outline = shadow_outline(id / 6 + uint(corner.y), shadow_length(scene.sun_direction));
    const float2 place = float2(corner.x * outline.x, outline.y);
    // The higher they are, the further away the sun throws their shadow.
    const float thrown = avatar.metres_up * length(scene.sun_direction.xz) / scene.sun_direction.y;
    const float2 flat = (float2(-away.y, away.x) * place.x + away * place.y) * avatar.scale + away * thrown;
    const float3 up = avatar.ground_normal;
    const float rise = -dot(up.xz, flat) / up.y;
    const float3 world = avatar.position + float3(flat.x, rise + 0.01 - avatar.metres_up, flat.y);
    const float haze = exp(-length(world - scene.views[view].eye_position) * 0.0016);
    return {scene.views[view].projection_from_world * float4(world, 1.0), place, half(haze), 0, 0};
}

/// A long soft shape: narrow and dark at the feet, wide and faint at the head.
static half shadow_strength(ShadowFragment in, float3 sun) {
    const float end = shadow_length(sun);
    const float along = saturate(in.place.y / end);
    const float distance = length(in.place - float2(0.0, along * end));
    const float cast_shadow = (1 - smoothstep(0.06, mix(kFeetReach, kHeadReach, along), distance)) * mix(0.62, 0.40, along);
    const float contact = (1 - smoothstep(0.0, kContactReach, length(in.place))) * 0.45;
    return half(1.0 - (1.0 - cast_shadow) * (1.0 - contact)) * in.clear;
}

fragment half4 avatar_shadow_fragment(ShadowFragment in [[stage_in]], half4 seen [[color(0)]],
                                      constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    return shadowed_once(seen, shadow_strength(in, scene.sun_direction));
}

/// Of one person before a window that is seen through, where nothing solid has been drawn.
fragment half4 avatar_shadow_alone_fragment(ShadowFragment in [[stage_in]],
                                            constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    return half4(kShadowShade, shadow_strength(in, scene.sun_direction));
}
