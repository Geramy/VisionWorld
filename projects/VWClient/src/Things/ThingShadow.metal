#include <VWClient/Render/ShaderTypes.h>
#include <VWClient/Things/ThingShaderTypes.h>

#include "../Render/Clouds.h"
#include "../Render/ShadowOnce.h"

using namespace metal;

struct ThingShadowFragment {
    float4 position [[position]];
    float3 world;
    uint shadow [[flat]];
    float strength [[flat]];
    uint view [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

/// From 0 to 1. Less for one that is hardly seen.
static float strength_of(VWThing thing, float3 eye) {
    constexpr float kSmallest = 0.002;
    const float3 place = thing.place;
    const float reach = length(float3(thing.size)) / 2.0;
    const float metres = max(distance(place, eye), 1.0);
    const float above = max(abs(eye.y - place.y + reach), 0.5);
    const float seen = 2.0 * reach * above / (metres * metres);
    return saturate(min(seen / kSmallest - 1.0, 4.0 * (1.0 - metres / VW_FURTHEST_SHADOW)));
}

vertex ThingShadowFragment thing_shadow_vertex(uint id [[vertex_id]], uint instance [[instance_id]],
                                               ushort view [[amplification_id]],
                                               const device VWThingShadow* shadows [[buffer(VWBufferIndexThings)]],
                                               constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    const device auto& shadow = shadows[instance];
    // The same for both eyes.
    const float strength = strength_of(shadow.thing, scene.views[0].eye_position);
    if (strength <= 0.0) {
        // All four corners in one place, so nothing is drawn.
        return {float4(0.0, 0.0, 0.0, 1.0), 0.0, instance, 0.0, view, 0, 0};
    }
    const float2 flat = shadow.along * (id & 1 ? 1.0 : -1.0) + shadow.across * (id >> 1 ? 1.0 : -1.0);
    const float3 up = shadow.ground_normal;
    const float3 world = shadow.ground + float3(flat.x, -dot(up.xz, flat) / up.y, flat.y);
    // Closer along the same line of sight, so that bumps of the ground do not hide it.
    const float3 to_eye = scene.views[view].eye_position - world;
    const float metres = length(to_eye);
    const float3 drawn = world + to_eye * min(0.5, 0.2 / max(metres, 0.001) + 0.02);
    return {scene.views[view].projection_from_world * float4(drawn, 1.0), world, instance, strength, view, 0, 0};
}

/// From where to where a ray is inside something, in metres along it.
struct Stretch {
    float from;
    float to;
};

static Stretch both(Stretch a, Stretch b) {
    return {max(a.from, b.from), min(a.to, b.to)};
}

constant float kFar = 1e6;

static Stretch between_sides(float from, float way) {
    const float slow = abs(way) < 1e-5 ? 1e-5 : way;
    const float a = (-0.5 - from) / slow;
    const float b = (0.5 - from) / slow;
    return {min(a, b), max(a, b)};
}

/// Where a t^2 + 2 b t + c is below 0.
static Stretch inside_round(float a, float b, float c, float climbs) {
    const float root = b * b - a * c;
    if (abs(a) < 1e-6) {
        return c < 0.0 ? Stretch{-kFar, kFar} : Stretch{kFar, -kFar};
    }
    if (a < 0.0) {
        // Steeper than the side of a cone: below its tip, up to where it leaves.
        const float split = root > 0.0 ? sqrt(root) : 0.0;
        const float low = min((-b - split) / a, (-b + split) / a);
        const float high = max((-b - split) / a, (-b + split) / a);
        return climbs > 0.0 ? Stretch{-kFar, low} : Stretch{high, kFar};
    }
    if (root <= 0.0) {
        return {kFar, -kFar};
    }
    return {(-b - sqrt(root)) / a, (-b + sqrt(root)) / a};
}

/// All shapes fill the box from -0.5 to 0.5; see ShapeMesh.
static Stretch inside(uint shape, float3 from, float3 way) {
    if (shape == 2) {
        return inside_round(dot(way, way), dot(from, way), dot(from, from) - 0.25, way.y);
    }
    const Stretch height = between_sides(from.y, way.y);
    if (shape == 3) {
        return both(height, inside_round(dot(way.xz, way.xz), dot(from.xz, way.xz),
                                         dot(from.xz, from.xz) - 0.25, way.y));
    }
    if (shape == 4) {
        const float below_tip = 0.5 - from.y;
        return both(height, inside_round(dot(way.xz, way.xz) - 0.25 * way.y * way.y,
                                         dot(from.xz, way.xz) + 0.25 * below_tip * way.y,
                                         dot(from.xz, from.xz) - 0.25 * below_tip * below_tip, way.y));
    }
    Stretch all = both(height, both(between_sides(from.x, way.x), between_sides(from.z, way.z)));
    if (shape == 5) {
        const float over = from.y - from.z;
        const float rises = way.y - way.z;
        const float meets = -over / (abs(rises) < 1e-5 ? 1e-5 : rises);
        all = both(all, rises > 0.0 ? Stretch{-kFar, meets} : Stretch{meets, kFar});
    }
    return all;
}

static float3 turned_back(float4 turn, float3 way) {
    const float3 twice = 2.0 * cross(-turn.xyz, way);
    return way + turn.w * twice + cross(-turn.xyz, twice);
}

/// Looks from the ground towards the sun, and asks for how long the thing is in the way.
[[early_fragment_tests]]
fragment half4 thing_shadow_fragment(ThingShadowFragment in [[stage_in]], half4 seen [[color(0)]],
                                     const device VWThingShadow* shadows [[buffer(VWBufferIndexThings)]],
                                     constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constexpr float kStrength = 0.6;
    const device auto& shadow = shadows[in.shadow];
    const device auto& thing = shadow.thing;
    const float3 size = thing.size;
    const Stretch hidden = inside(shadow.shape, turned_back(thing.turn, in.world - thing.place) / size,
                                  turned_back(thing.turn, scene.sun_direction) / size);
    const float from = max(hidden.from, 0.0);
    const float smallest = min3(size.x, size.y, size.z);
    const float soft = clamp(0.3 * smallest, 0.01, 0.12) + 0.03 * from;
    const float covered = smoothstep(0.0, soft, hidden.to - from);
    if (covered <= 0.0) {
        return seen;
    }
    const float sunlight = sunlight_at(in.world, scene.sun_direction, scene.clouds);
    return shadowed_once(seen, half(covered * kStrength * in.strength * mix(0.4, 1.0, sunlight)));
}
