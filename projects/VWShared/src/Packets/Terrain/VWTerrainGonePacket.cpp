#include <VWShared/Packets/Terrain/VWTerrainGonePacket.hpp>

#include <VWShared/Packets/Core/StructPayload.hpp>
#include <VWShared/Packets/Terrain/PieceWire.hpp>

namespace vw::packets {

std::optional<VWTerrainGonePacket> VWTerrainGonePacket::do_parse(ByteView payload) {
    const auto id = StructPayload<wire::PieceId>::read_exact(payload);
    if (!id) {
        return std::nullopt;
    }
    const auto chunk = PieceWire::read(*id);
    return chunk.is_valid() ? std::optional{VWTerrainGonePacket{chunk}} : std::nullopt;
}

void VWTerrainGonePacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::PieceId>::append(PieceWire::write(chunk_), out);
}

}  // namespace vw::packets
