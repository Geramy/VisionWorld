#pragma once

#include <VWShared/Globe/PieceId.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

namespace vw::packets {

/// The player is far from a piece of land, and is to forget it. The server sends
/// it anew when they come back.
class VWTerrainGonePacket : public IVWTcpPacket<VWTerrainGonePacket> {
public:
    static constexpr PacketId kId = PacketId::TerrainGone;

    explicit VWTerrainGonePacket(const globe::PieceId& chunk) : chunk_(chunk) {}

    [[nodiscard]] const globe::PieceId& chunk() const { return chunk_; }

private:
    friend class IVWPacket<VWTerrainGonePacket>;

    [[nodiscard]] static std::optional<VWTerrainGonePacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    globe::PieceId chunk_;
};

}  // namespace vw::packets
