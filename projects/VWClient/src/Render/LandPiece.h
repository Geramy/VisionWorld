#pragma once

#include <VWClient/Render/ShaderTypes.h>

#include <metal_stdlib>

/// A point of a piece of land in the scene, and the light on it.
struct PiecePoint {
    float3 world;
    float3 normal;
};

inline float3 piece_up(constant VWLandPiece& piece, float2 place) {
    return piece.up + piece.up_column * place.x + piece.up_row * place.y;
}

/// `place` goes from 0 to 1 along each side. The same as PieceShape::at().
inline float3 piece_world(constant VWLandPiece& piece, float2 place, float height) {
    const float3 along_column = piece.column + piece.twist * place.y;
    const float3 along_row = piece.row + piece.row_bend * place.y;
    return piece.corner + (along_column + piece.column_bend * place.x) * place.x + along_row * place.y +
           piece_up(piece, place) * height;
}

/// `rise` counts metres for each cell of average size.
inline float3 piece_normal(constant VWLandPiece& piece, float2 place, float2 rise) {
    constexpr float kCells = VWLandPointsPerSide - 1;
    const float share = kCells * piece.metres_apart;
    const float3 up = piece_up(piece, place);
    return metal::normalize(metal::cross(piece.row + up * (rise.y * share), piece.column + up * (rise.x * share)));
}

inline PiecePoint piece_point(constant VWLandPiece& piece, float2 place, float height, float2 rise) {
    return {piece_world(piece, place, height), piece_normal(piece, place, rise)};
}
