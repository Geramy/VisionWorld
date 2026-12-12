#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>
#include <VWShared/Terrain/OverviewTileId.hpp>

#include <cstdint>

namespace vw::packets {

/// Asks for a piece of the world seen from far above, for a map. Each is answered by
/// one VWLandOverviewPacket. Until that comes, further ones are ignored.
class VWLandOverviewRequestPacket : public IVWTcpPacket<VWLandOverviewRequestPacket> {
public:
    static constexpr PacketId kId = PacketId::LandOverviewRequest;

    /// `known_version` is the one that the player has, or 0.
    VWLandOverviewRequestPacket(const OverviewTileId& tile, std::uint32_t known_version)
        : tile_(tile), known_version_(known_version) {}

    /// May be a tile that does not exist.
    [[nodiscard]] const OverviewTileId& tile() const { return tile_; }
    [[nodiscard]] std::uint32_t known_version() const { return known_version_; }

private:
    friend class IVWPacket<VWLandOverviewRequestPacket>;

    [[nodiscard]] static std::optional<VWLandOverviewRequestPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    OverviewTileId tile_;
    std::uint32_t known_version_;
};

}  // namespace vw::packets
