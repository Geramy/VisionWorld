#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>
#include <VWShared/Terrain/OverviewTile.hpp>

#include <cstddef>
#include <memory>

namespace vw::packets {

/// The answer to a VWLandOverviewRequestPacket. Copies share the land.
class VWLandOverviewPacket : public IVWTcpPacket<VWLandOverviewPacket> {
public:
    static constexpr PacketId kId = PacketId::LandOverview;

    explicit VWLandOverviewPacket(std::shared_ptr<const OverviewTile> land);
    /// Says that there is no such tile, or that the player has the newest.
    explicit VWLandOverviewPacket(const OverviewTileId& tile) : tile_(tile) {}

    /// The tile that was asked for, which may not exist.
    [[nodiscard]] const OverviewTileId& tile() const { return tile_; }
    /// Null when there is nothing new.
    [[nodiscard]] const std::shared_ptr<const OverviewTile>& land() const { return land_; }

    /// About how many bytes it takes to send.
    [[nodiscard]] std::size_t packed_size() const {
        return packed_heights_ ? packed_heights_->size() : 0;
    }

private:
    friend class IVWPacket<VWLandOverviewPacket>;

    VWLandOverviewPacket(std::shared_ptr<const OverviewTile> land, ByteBuffer packed_heights);

    [[nodiscard]] static std::optional<VWLandOverviewPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    OverviewTileId tile_;
    std::shared_ptr<const OverviewTile> land_;
    /// Packed once, however many players it goes to.
    std::shared_ptr<const ByteBuffer> packed_heights_;
};

}  // namespace vw::packets
