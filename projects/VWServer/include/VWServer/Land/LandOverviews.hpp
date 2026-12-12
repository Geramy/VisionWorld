#pragma once

#include <VWServer/Land/LandStore.hpp>
#include <VWShared/Packets/Terrain/VWLandOverviewPacket.hpp>

#include <cstddef>
#include <cstdint>
#include <map>

namespace vw::server {

/// The land seen from far above, for maps. Made from the seed and from what people
/// changed, and kept while there is room.
class LandOverviews {
public:
    /// One takes about 80 kB.
    static constexpr std::size_t kMaxTiles = 256;

    explicit LandOverviews(const LandStore& store, std::size_t max_tiles = kMaxTiles)
        : store_(store), max_tiles_(max_tiles) {}

    /// Grows with every change to the land under the tile.
    [[nodiscard]] std::uint32_t version_of(const OverviewTileId& id) const;

    [[nodiscard]] bool has_ready(const OverviewTileId& id) const;

    /// True when get() does not have to wait until areas are worked out. Otherwise has them
    /// worked out, so ask again later.
    [[nodiscard]] bool is_ready(const OverviewTileId& id) const {
        return has_ready(id) || store_.generator().is_ready(id);
    }

    /// Only for a valid tile. The reference stays valid until the next call.
    [[nodiscard]] const packets::VWLandOverviewPacket& get(const OverviewTileId& id);

private:
    struct Overview {
        packets::VWLandOverviewPacket packet;
        std::uint64_t last_use = 0;
    };

    [[nodiscard]] packets::VWLandOverviewPacket make(const OverviewTileId& id) const;
    void drop_longest_unused();

    const LandStore& store_;
    std::size_t max_tiles_;
    std::map<OverviewTileId, Overview> tiles_;
    std::uint64_t use_count_ = 0;
};

}  // namespace vw::server
