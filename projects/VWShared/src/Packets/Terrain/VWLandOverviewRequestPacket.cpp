#include <VWShared/Packets/Terrain/VWLandOverviewRequestPacket.hpp>

#include <VWSchemas/terrain/LandOverview_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWLandOverviewRequestPacket> VWLandOverviewRequestPacket::do_parse(ByteView payload) {
    const auto request = StructPayload<wire::OverviewRequest>::read_exact(payload);
    if (!request) {
        return std::nullopt;
    }
    const auto& tile = request->tile();
    return VWLandOverviewRequestPacket{{.level = tile.level(), .x = tile.x(), .z = tile.z()},
                                       request->known_version()};
}

void VWLandOverviewRequestPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::OverviewRequest>::append({{tile_.level, tile_.x, tile_.z}, known_version_},
                                                 out);
}

}  // namespace vw::packets
