#pragma once

#include <VWClient/Render/ShaderTypes.h>
#include <VWClientCore/Land/PieceShape.hpp>

namespace vw::client {

/// A piece of land as the shaders want it.
struct PlacedPiece {
    [[nodiscard]] static simd_float3 vector_of(const globe::Vector& v) {
        return {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
    }

    /// `sea_height` is the level of the sea, as the heights of the piece count it.
    [[nodiscard]] static VWLandPiece of(const PieceShape& shape, float metres_apart,
                                        float sea_height) {
        return {.corner = vector_of(shape.corner),
                .column = vector_of(shape.column),
                .row = vector_of(shape.row),
                .column_bend = vector_of(shape.column_bend),
                .row_bend = vector_of(shape.row_bend),
                .twist = vector_of(shape.twist),
                .up = vector_of(shape.up),
                .up_column = vector_of(shape.up_column),
                .up_row = vector_of(shape.up_row),
                .sea_height = sea_height,
                .metres_apart = metres_apart};
    }
};

}  // namespace vw::client
