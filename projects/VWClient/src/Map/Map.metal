#include <VWClient/Map/MapShaderTypes.h>
#include <VWClient/Render/ShaderTypes.h>

#include <metal_stdlib>

using namespace metal;

struct MapDiscFragment {
    float4 position [[position]];
    /// From the centre; 1 is the rim.
    float2 place;
    float2 sheet;
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

static float4 on_screen(float3 world, ushort view, constant VWMapDisc& disc,
                        constant VWSceneUniforms& scene) {
    float4 position = scene.views[view].projection_from_world * float4(world, 1.0);
    if (disc.is_in_view) {
        // Far away for the system, as in Sign.metal.
        position.z = 0.0;
    }
    return position;
}

static float2 corner_of(uint id) {
    return float2(id & 1, id >> 1) * 2.0 - 1.0;
}

vertex MapDiscFragment map_disc_vertex(uint id [[vertex_id]], ushort view [[amplification_id]],
                                       constant VWMapDisc& disc [[buffer(VWMapBufferIndexDisc)]],
                                       constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    // A little larger than the rim, for its soft edge.
    const float2 place = corner_of(id) * 1.06;
    return {on_screen(disc.centre + disc.right * place.x + disc.up * place.y, view, disc, scene), place,
            disc.sheet_centre + disc.sheet_right * place.x + disc.sheet_up * place.y, 0, 0};
}

/// How much of a pixel is covered by the lines between cities.
static float city_lines(float2 place, constant VWMapDisc& disc) {
    if (disc.squares == 0.0) {
        return 0.0;
    }
    const float2 squares = disc.in_square + float2(place.x, -place.y) * disc.squares;
    const float2 pixel = fwidth(squares);
    const float2 distance = abs(fract(squares + 0.5) - 0.5) / pixel;
    // Close together they would hide the land.
    const float faint = smoothstep(0.1, 0.02, max(pixel.x, pixel.y));
    return (1.0 - smoothstep(0.4, 1.4, min(distance.x, distance.y))) * mix(0.12, 0.6, faint);
}

fragment float4 map_disc_fragment(MapDiscFragment in [[stage_in]],
                                  constant VWMapDisc& disc [[buffer(VWMapBufferIndexDisc)]],
                                  texture2d<float> picture [[texture(0)]]) {
    constexpr sampler smooth(filter::linear, mip_filter::linear, max_anisotropy(2));
    constexpr float3 kUnknown = float3(0.045, 0.055, 0.065);
    const float4 land = picture.sample(smooth, in.sheet);
    float3 color = land.rgb + kUnknown * (1.0 - land.a);
    color = mix(color, float3(0.9), city_lines(in.place, disc));

    const float from_centre = length(in.place);
    const float pixel = fwidth(from_centre);
    const float rim = smoothstep(0.975 - pixel, 0.975 + pixel, from_centre);
    color = mix(color * mix(1.0, 0.75, smoothstep(0.8, 1.0, from_centre)), float3(0.80), rim);
    const float alpha = 1.0 - smoothstep(1.0 - pixel, 1.0 + pixel, from_centre);
    // Nothing there must not hide what is behind.
    if (alpha < 0.01) {
        discard_fragment();
    }
    return float4(color, alpha);
}

struct MapMarkFragment {
    float4 position [[position]];
    /// From the middle of the mark; 1 is its edge.
    float2 place;
    uint kind [[flat]];
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex MapMarkFragment map_mark_vertex(uint id [[vertex_id]], uint instance [[instance_id]],
                                       ushort view [[amplification_id]],
                                       constant VWMapDisc& disc [[buffer(VWMapBufferIndexDisc)]],
                                       constant VWMapMark* marks [[buffer(VWMapBufferIndexMarks)]],
                                       constant VWSceneUniforms& scene [[buffer(VWBufferIndexScene)]]) {
    constant auto& mark = marks[instance];
    const float2 place = corner_of(id) * 1.1;
    const float2 up = mark.kind == VWMapMarkSelf ? disc.self_up : float2(0.0, 1.0);
    const float2 from_middle = mark.kind == VWMapMarkMarked ? place + float2(0.0, 0.9) : place;
    const float2 on_map = mark.place + (from_middle.x * float2(up.y, -up.x) + from_middle.y * up) * mark.size;
    // Just in front of the map, and later marks in front of earlier ones.
    const float3 to_viewer = normalize(cross(disc.right, disc.up)) * (0.002 + 0.00001 * float(instance));
    return {on_screen(disc.centre + to_viewer + disc.right * on_map.x + disc.up * on_map.y, view, disc,
                      scene),
            place, mark.kind, 0, 0};
}

static float distance_to_line(float2 place, float2 from, float2 to) {
    const float2 along = to - from;
    const float2 offset = place - from;
    return length(offset - along * saturate(dot(offset, along) / dot(along, along)));
}

/// An arrow that points up, negative inside. Both halves are alike.
static float distance_to_arrow(float2 place) {
    place.x = abs(place.x);
    constexpr float2 tip = float2(0.0, 0.86);
    constexpr float2 wing = float2(0.62, -0.70);
    constexpr float2 notch = float2(0.0, -0.38);
    const float edge = min(distance_to_line(place, tip, wing), distance_to_line(place, wing, notch));
    const auto is_left_of = [&](float2 from, float2 to) {
        const float2 along = to - from;
        return along.x * (place.y - from.y) - along.y * (place.x - from.x) > 0.0;
    };
    const bool is_inside = !is_left_of(tip, wing) && !is_left_of(wing, notch);
    return is_inside ? -edge : edge;
}

static float distance_to_north_letter(float2 place) {
    constexpr float2 corner = float2(0.27, 0.42);
    const float sides = distance_to_line(float2(abs(place.x), place.y), float2(corner.x, -corner.y), corner);
    return min(sides, distance_to_line(place, float2(-corner.x, corner.y), float2(corner.x, -corner.y))) - 0.085;
}

static float distance_to_cross(float2 place) {
    place = abs(place);
    return distance_to_line(place, float2(0.0), float2(0.42)) - 0.1;
}

/// A pin with its point at the bottom, which stands on the place.
static float distance_to_pin(float2 place) {
    constexpr float2 point = float2(0.0, -0.88);
    constexpr float2 middle = float2(0.0, 0.28);
    const float along = saturate((place.y - point.y) / (middle.y - point.y));
    const float2 nearest = mix(point, middle, along);
    return length(place - nearest) - mix(0.02, 0.52, along);
}

fragment float4 map_mark_fragment(MapMarkFragment in [[stage_in]]) {
    constexpr float3 kDark = float3(0.012, 0.015, 0.02);
    constexpr float3 kLight = float3(0.95);
    constexpr float3 kPerson = float3(1.0, 0.50, 0.04);
    constexpr float3 kMarked = float3(0.92, 0.05, 0.11);
    // How far outside the filled shape, how wide the dark line around it is.
    float outside = 0.0;
    float line = 0.0;
    float3 color = kLight;
    switch (in.kind) {
        case VWMapMarkPerson:
            outside = length(in.place) - 0.68;
            line = 0.28;
            color = kPerson;
            break;
        case VWMapMarkNorth:
            outside = distance_to_north_letter(in.place);
            line = 2.0;
            break;
        case VWMapMarkClose:
            outside = distance_to_cross(in.place);
            line = 2.0;
            break;
        case VWMapMarkMarked:
            outside = max(distance_to_pin(in.place), 0.2 - length(in.place - float2(0.0, 0.28)));
            line = 0.14;
            color = kMarked;
            break;
        default:
            outside = distance_to_arrow(in.place);
            line = 0.16;
            break;
    }
    const float pixel = fwidth(in.place.x) + fwidth(in.place.y);
    const float filled = 1.0 - smoothstep(-0.5 * pixel, 0.5 * pixel, outside);
    const float edge = max(outside - line, length(in.place) - 1.0);
    const float alpha = 1.0 - smoothstep(-0.5 * pixel, 0.5 * pixel, edge);
    if (alpha < 0.01) {
        discard_fragment();
    }
    return float4(mix(kDark, color, filled), alpha);
}
