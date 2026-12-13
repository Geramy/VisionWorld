#include <metal_stdlib>

using namespace metal;

#include <VWClient/Map/MapShaderTypes.h>

struct MapCityFragment {
    float4 position [[position]];
    /// From 0 to 1 inside the city.
    float2 place;
    float pixels [[flat]];
    uint look [[flat]];
};

vertex MapCityFragment map_cities_vertex(uint id [[vertex_id]],
                                         uint number [[instance_id]],
                                         constant VWMapCity* cities [[buffer(VWMapBufferIndexArea)]],
                                         constant VWMapSheet& sheet [[buffer(VWMapBufferIndexSheet)]]) {
    constant VWMapCity& city = cities[number];
    const float2 place = float2(id & 1, id >> 1);
    const float2 on_sheet =
        (city.corner + city.along_x * place.x + city.along_z * place.y) / (0.5 * sheet.metres);
    return {float4(on_sheet.x, -on_sheet.y, 0.5, 1.0), place, city.pixels, city.look};
}

/// What others have is dark, and what is left of a city has a light frame, so the two differ
/// for everyone, whatever colours they see.
fragment float4 map_cities_fragment(MapCityFragment in [[stage_in]]) {
    constexpr float3 kFree = float3(0.62, 1.0, 0.62);
    constexpr float3 kTaken = float3(0.16, 0.05, 0.03);
    constexpr float3 kForAll = float3(0.35, 0.80, 1.0);
    // In pixels.
    constexpr float kGap = 1.0;
    constexpr float kFrame = 1.5;
    constexpr float kStripe = 5.0;
    const float2 to_side = min(in.place, 1.0 - in.place) * in.pixels;
    const float to_end = min(to_side.x, to_side.y);
    const float frame = smoothstep(kGap - 0.5, kGap + 0.5, to_end) *
                        (1.0 - smoothstep(kGap + kFrame - 0.5, kGap + kFrame + 0.5, to_end));
    const float along = (in.position.x + in.position.y) * M_SQRT1_2_F / kStripe;
    const float stripe = smoothstep(0.35, 0.65, abs(fract(0.5 * along) * 2.0 - 1.0));

    float3 color = kFree;
    float alpha = 0.0;
    switch (in.look) {
        case VWMapCityPartlyFree:
            color = mix(kTaken, kFree, frame);
            alpha = mix(0.6 * stripe, 0.75, frame);
            break;
        case VWMapCityTaken:
            color = kTaken;
            alpha = 0.6;
            break;
        case VWMapCityForAll:
            color = kForAll;
            alpha = mix(0.25, 0.9, frame);
            break;
        default:
            // The player's own, which OwnLand.metal colours.
            break;
    }
    return float4(color * alpha, alpha);
}
