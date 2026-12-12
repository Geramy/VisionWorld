#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>
#include <VWShared/Terrain/TerrainChunkId.hpp>

namespace vw::packets {

/// The player is far from a piece of land, and is to forget it. The server sends
/// it anew when they come back.
class VWTerrainGonePacket : public IVWTcpPacket<VWTerrainGonePacket> {
public:
    static constexpr PacketId kId = PacketId::TerrainGone;

    explicit VWTerrainGonePacket(const TerrainChunkId& chunk) : chunk_(chunk) {}

    [[nodiscard]] const TerrainChunkId& chunk() const { return chunk_; }

private:
    friend class IVWPacket<VWTerrainGonePacket>;

    [[nodiscard]] static std::optional<VWTerrainGonePacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    TerrainChunkId chunk_;
};

}  // namespace vw::packets
