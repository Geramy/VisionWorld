#include <VWShared/Packets/Terrain/VWLandOverviewRequestPacket.hpp>

#include <VWSchemas/terrain/LandOverview_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>
#include <VWShared/Packets/Terrain/PieceWire.hpp>

namespace vw::packets {

std::optional<VWLandOverviewRequestPacket> VWLandOverviewRequestPacket::do_parse(ByteView payload) {
    const auto request = StructPayload<wire::OverviewRequest>::read_exact(payload);
    if (!request) {
        return std::nullopt;
    }
    return VWLandOverviewRequestPacket{PieceWire::read(request->tile()), request->known_version()};
}

void VWLandOverviewRequestPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::OverviewRequest>::append({PieceWire::write(tile_), known_version_}, out);
}

}  // namespace vw::packets
