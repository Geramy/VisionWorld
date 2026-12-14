#include <VWShared/Packets/Session/VWCompanionRequestPacket.hpp>

#include <VWSchemas/session/CompanionRequest_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWCompanionRequestPacket> VWCompanionRequestPacket::do_parse(ByteView payload) {
    const auto request = StructPayload<wire::CompanionRequest>::read_exact(payload);
    if (!request || request->action() > 1) {
        return std::nullopt;
    }
    return VWCompanionRequestPacket{request->action() == 1};
}

void VWCompanionRequestPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::CompanionRequest>::append(wire::CompanionRequest{static_cast<std::uint8_t>(spawn_)}, out);
}

}  // namespace vw::packets
