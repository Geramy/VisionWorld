#pragma once

#include <VWClient/Render/PeopleShaderTypes.h>

#include <metal_stdlib>

/// One point of somebody, where their pose takes it.
struct PosedPoint {
    float3 world;
    float3 normal;

    /// `moved` is what face and joints add to where the point rests.
    PosedPoint(const device VWPersonPoint& in, constant VWPersonBody& body, const device VWPersonBone* own,
               float3 moved) {
        float4 rows[3] = {0.0, 0.0, 0.0};
        for (int i = 0; i < 4; ++i) {
            const float weight = float(in.weights[i]) / 255.0;
            for (int row = 0; row < 3; ++row) {
                rows[row] += weight * own[in.bones[i]].rows[row];
            }
        }
        const float3 rest = body.low + body.size * float3(in.place[0], in.place[1], in.place[2]) / 65535.0;
        const float4 at = float4(rest + moved, 1.0);
        world = float3(metal::dot(rows[0], at), metal::dot(rows[1], at), metal::dot(rows[2], at));
        const float3 straight = unfolded(float2(in.normal[0], in.normal[1]) / 32767.0);
        normal = metal::normalize(float3(metal::dot(rows[0].xyz, straight), metal::dot(rows[1].xyz, straight),
                                         metal::dot(rows[2].xyz, straight)));
    }

private:
    /// The other way round of folded() in tools/avatar/packing/person_file.py.
    static float3 unfolded(float2 flat) {
        float3 normal = float3(flat, 1.0 - metal::abs(flat.x) - metal::abs(flat.y));
        const float below = metal::saturate(-normal.z);
        normal.xy += metal::select(float2(below), float2(-below), normal.xy >= 0.0);
        return metal::normalize(normal);
    }
};

/// What face and joints add to a point. `point` counts from the first of its level.
static inline float3 moved_by_shapes(uint point, constant VWPersonBody& body, const device uint* starts,
                                     const device VWPersonMove* moves, const device float* shares) {
    if (point >= body.moved_count) {
        return 0.0;
    }
    float3 sum = 0.0;
    for (uint i = starts[body.first_start + point]; i < starts[body.first_start + point + 1]; ++i) {
        const device auto& move = moves[i];
        sum += float3(move.offset[0], move.offset[1], move.offset[2]) * shares[move.shape];
    }
    return sum * (body.move_size / 32767.0);
}
