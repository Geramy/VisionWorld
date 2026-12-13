#pragma once

#include <VWClientCore/Land/FarMesh.hpp>
#include <VWShared/Terrain/OverviewTileId.hpp>

#import <Metal/Metal.h>

#include <array>
#include <cstdint>
#include <map>
#include <memory>

namespace vw::client {

/// One tile of far land in the memory of the graphics chip; see FarMesh.
struct FarPatch {
    std::uint32_t version;
    id<MTLBuffer> points;
    std::array<FarMesh::Reach, FarMesh::kBlocks> blocks;
    /// Over all blocks.
    FarMesh::Reach whole;
};

/// Land that is seen from afar and ready to draw.
struct FarLand {
    std::map<OverviewTileId, std::shared_ptr<const FarPatch>> patches;
};

}  // namespace vw::client
