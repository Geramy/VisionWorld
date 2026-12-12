#include <VWShared/Packets/Transport/VWUdpTicketPacket.hpp>

#include <VWShared/Packets/Core/StructPayload.hpp>

namespace vw::packets {

std::optional<VWUdpTicketPacket> VWUdpTicketPacket::do_parse(ByteView payload) {
    const auto ticket = StructPayload<wire::UdpTicket>::read_exact(payload);
    return ticket ? std::optional{VWUdpTicketPacket{net::UdpTicket{*ticket}}} : std::nullopt;
}

void VWUdpTicketPacket::do_write(ByteBuffer& out) const {
    StructPayload<wire::UdpTicket>::append(ticket_.to_wire(), out);
}

}  // namespace vw::packets
