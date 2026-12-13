#include <metal_stdlib>

using namespace metal;

#include <VWClient/Map/MapShaderTypes.h>

struct MapCitiesFragment {
    float4 position [[position]];
    /// In cities from the corner of the first one.
    float2 place;
};

vertex MapCitiesFragment map_cities_vertex(uint id [[vertex_id]],
                                           constant VWMapCities& cities [[buffer(VWMapBufferIndexArea)]],
                                           constant VWMapSheet& sheet [[buffer(VWMapBufferIndexSheet)]]) {
    const float2 place = float2(id & 1, id >> 1) * float(VWMapCitiesPerSide);
    const float2 on_sheet = (cities.corner + place * cities.metres) / (0.5 * sheet.metres);
    return {float4(on_sheet.x, -on_sheet.y, 0.5, 1.0), place};
}

/// Free land stays as it is, inside a light frame. What others have is dark, so the two
/// differ for everyone, whatever colours they see.
fragment float4 map_cities_fragment(MapCitiesFragment in [[stage_in]],
                                    constant VWMapCities& cities [[buffer(VWMapBufferIndexArea)]]) {
    constexpr float3 kFree = float3(0.62, 1.0, 0.62);
    constexpr float3 kTaken = float3(0.16, 0.05, 0.03);
    constexpr float3 kForAll = float3(0.35, 0.80, 1.0);
    // In pixels.
    constexpr float kGap = 1.0;
    constexpr float kFrame = 1.5;
    constexpr float kStripe = 5.0;
    const int2 city = clamp(int2(in.place), 0, VWMapCitiesPerSide - 1);
    const uint look = cities.looks[city.y * VWMapCitiesPerSide + city.x];

    const float pixels = cities.metres / cities.pixel;
    const float2 inside = fract(in.place);
    const float2 to_side = min(inside, 1.0 - inside) * pixels;
    const float to_end = min(to_side.x, to_side.y);
    const float frame = smoothstep(kGap - 0.5, kGap + 0.5, to_end) *
                        (1.0 - smoothstep(kGap + kFrame - 0.5, kGap + kFrame + 0.5, to_end));
    const float along = (in.position.x + in.position.y) * M_SQRT1_2_F / kStripe;
    const float stripe = smoothstep(0.35, 0.65, abs(fract(0.5 * along) * 2.0 - 1.0));

    float3 color = kFree;
    float alpha = 0.0;
    switch (look) {
        case VWMapCityFree:
            alpha = 0.75 * frame;
            break;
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
            // Unknown, or the player's own, which OwnLand.metal colours.
            break;
    }
    return float4(color * alpha, alpha);
}
