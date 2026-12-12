#include <VWShared/Packets/Session/VWVersionRefusedPacket.hpp>

#include <VWSchemas/session/VersionRefused_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWVersionRefusedPacket> VWVersionRefusedPacket::do_parse(ByteView payload) {
    const auto refused = StructPayload<wire::VersionRefused>::read_exact(payload);
    return refused ? std::optional{VWVersionRefusedPacket{refused->server_version()}}
                   : std::nullopt;
}

void VWVersionRefusedPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::VersionRefused>::append(wire::VersionRefused{server_version_}, out);
}

}  // namespace vw::packets
