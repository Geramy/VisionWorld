#include <VWShared/Packets/Terrain/VWTerrainGonePacket.hpp>

#include <VWSchemas/terrain/TerrainChunk_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWTerrainGonePacket> VWTerrainGonePacket::do_parse(ByteView payload) {
    const auto id = StructPayload<wire::TerrainChunkId>::read_exact(payload);
    if (!id) {
        return std::nullopt;
    }
    const TerrainChunkId chunk{.x = id->x(), .z = id->z()};
    return chunk.is_valid() ? std::optional{VWTerrainGonePacket{chunk}} : std::nullopt;
}

void VWTerrainGonePacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::TerrainChunkId>::append({chunk_.x, chunk_.z}, out);
}

}  // namespace vw::packets
