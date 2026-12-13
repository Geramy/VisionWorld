#pragma once

#include <VWClientCore/Land/FarDetail.hpp>
#include <VWClientCore/Land/FarMesh.hpp>
#include <VWShared/Globe/PieceId.hpp>

#import <Metal/Metal.h>

#include <array>
#include <cstdint>
#include <map>
#include <memory>

namespace vw::client {

/// One tile of far land in the memory of the graphics chip; see FarMesh.
struct FarPatch {
    std::uint32_t version;
    /// The height and the rise along x and z of every point; see VWFarTile. It is in the place of points in a buffer, as
    /// pixels read it too.
    id<MTLTexture> ground;
    std::array<FarMesh::Reach, FarMesh::kBlocks> blocks;
    /// Over all blocks.
    FarMesh::Reach whole;
    std::array<FarDetail::Block, FarMesh::kBlocks> detail;
    /// The surface of rivers and lakes, and where that of each block begins; see WaterMesh.
    /// Null when there is none.
    id<MTLBuffer> water;
    std::array<std::uint32_t, FarMesh::kBlocks + 1> water_starts;
};

/// Land that is seen from afar and ready to draw.
struct FarLand {
    std::map<globe::PieceId, std::shared_ptr<const FarPatch>> patches;
};

}  // namespace vw::client
