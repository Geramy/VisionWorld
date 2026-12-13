#pragma once

#include <VWShared/Terrain/OverviewTile.hpp>
#include <VWShared/Globe/PieceId.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <cstdint>
#include <map>
#include <memory>

namespace vw::server {

/// The chunks that people changed, as they are now, sorted by the tiles that show them
/// from far above. Looking at a tile costs the same however much changed elsewhere.
class ChangedLand {
public:
    struct Under {
        std::map<globe::PieceId, std::shared_ptr<const TerrainChunk>> chunks;
        /// Grows with every change to one of them.
        std::uint32_t change_count = 0;
    };

    void put(const std::shared_ptr<const TerrainChunk>& chunk);

    [[nodiscard]] const Under& under(const globe::PieceId& tile) const;

private:
    std::map<globe::PieceId, Under> tiles_;
};

}  // namespace vw::server
