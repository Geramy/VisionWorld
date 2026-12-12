#pragma once

#include <VWShared/Packets/Core/IVWTcpPacket.hpp>
#include <VWShared/Terrain/TerrainChunk.hpp>

#include <cstddef>
#include <memory>

namespace vw::packets {

/// A piece of land near the player. It is sent once, and again when it changes.
/// The player keeps it until VWTerrainGonePacket. Copies share the land.
class VWTerrainChunkPacket : public IVWTcpPacket<VWTerrainChunkPacket> {
public:
    static constexpr PacketId kId = PacketId::TerrainChunk;

    explicit VWTerrainChunkPacket(std::shared_ptr<const TerrainChunk> chunk);

    [[nodiscard]] const std::shared_ptr<const TerrainChunk>& chunk() const { return chunk_; }

    /// About how many bytes it takes to send.
    [[nodiscard]] std::size_t packed_size() const { return packed_heights_->size(); }

private:
    friend class IVWPacket<VWTerrainChunkPacket>;

    VWTerrainChunkPacket(std::shared_ptr<const TerrainChunk> chunk, ByteBuffer packed_heights);

    [[nodiscard]] static std::optional<VWTerrainChunkPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    std::shared_ptr<const TerrainChunk> chunk_;
    /// Packed once, however many players it goes to.
    std::shared_ptr<const ByteBuffer> packed_heights_;
};

}  // namespace vw::packets
