#include <VWShared/Packets/Session/VWPlayerLeftPacket.hpp>

#include <VWSchemas/session/PlayerLeft_generated.h>
#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWPlayerLeftPacket> VWPlayerLeftPacket::do_parse(ByteView payload) {
    const auto left = StructPayload<wire::PlayerLeft>::read_exact(payload);
    return left ? std::optional{VWPlayerLeftPacket{PlayerId{left->player_id()}}} : std::nullopt;
}

void VWPlayerLeftPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::PlayerLeft>::append(wire::PlayerLeft{static_cast<std::uint64_t>(player_)},
                                            out);
}

}  // namespace vw::packets
