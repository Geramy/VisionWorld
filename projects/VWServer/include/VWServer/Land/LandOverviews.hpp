#pragma once

#include <VWServer/Land/LandStore.hpp>
#include <VWShared/Packets/Terrain/VWLandOverviewPacket.hpp>

#include <cstddef>
#include <cstdint>
#include <map>

namespace vw::server {

/// The land seen from far above, for maps. Made from the plan and from what people
/// changed, and kept while there is room.
class LandOverviews {
public:
    /// One takes about 80 kB.
    static constexpr std::size_t kMaxTiles = 256;

    explicit LandOverviews(const LandStore& store, std::size_t max_tiles = kMaxTiles)
        : store_(store), max_tiles_(max_tiles) {}

    /// Grows with every change to the land under the tile.
    [[nodiscard]] std::uint32_t version_of(const globe::PieceId& id) const;

    [[nodiscard]] bool has_ready(const globe::PieceId& id) const;

    /// True when get() does not have to wait until areas are worked out. Otherwise has them
    /// worked out, so ask again later.
    [[nodiscard]] bool is_ready(const globe::PieceId& id) const {
        return has_ready(id) || store_.maker().is_ready(id, nature::Need::Later);
    }

    /// Only for a valid tile. The reference stays valid until the next call.
    [[nodiscard]] const packets::VWLandOverviewPacket& get(const globe::PieceId& id);

private:
    struct Overview {
        packets::VWLandOverviewPacket packet;
        std::uint64_t last_use = 0;
    };

    [[nodiscard]] packets::VWLandOverviewPacket make(const globe::PieceId& id) const;
    void drop_longest_unused();

    const LandStore& store_;
    std::size_t max_tiles_;
    std::map<globe::PieceId, Overview> tiles_;
    std::uint64_t use_count_ = 0;
};

}  // namespace vw::server
