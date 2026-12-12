#include <metal_stdlib>

using namespace metal;

#include <VWClient/Hud/FlatSpace.h>
#include <VWClient/Render/ShaderTypes.h>

struct GazeAreaFragment {
    float4 position [[position]];
    /// From the centre, in metres.
    float2 place;
    uint layer [[render_target_array_index]];
    uint viewport [[viewport_array_index]];
};

vertex GazeAreaFragment gaze_area_vertex(uint id [[vertex_id]], ushort view [[amplification_id]],
                                         constant VWGazeArea& area [[buffer(VWBufferIndexGazeArea)]],
                                         constant VWFlatSpace& space
                                         [[buffer(VWBufferIndexFlatSpace)]]) {
    const float2 place = float2(id & 1, id >> 1) * 2.0 - 1.0;
    const float3 at = area.centre + area.right * place.x + area.up * place.y;
    return {on_screen(at, view, space),
            place * float2(length(area.right), length(area.up)), 0, 0};
}

fragment uint gaze_area_fragment(GazeAreaFragment in [[stage_in]],
                                 constant VWGazeArea& area [[buffer(VWBufferIndexGazeArea)]]) {
    const float2 half_size = float2(length(area.right), length(area.up));
    const float2 beyond = max(abs(in.place) - half_size + area.corner, 0.0);
    if (length(beyond) > area.corner) {
        discard_fragment();
    }
    return area.number;
}
