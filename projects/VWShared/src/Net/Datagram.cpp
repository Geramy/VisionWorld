#include <VWShared/Net/Datagram.hpp>

#include <VWShared/Packets/Core/FrameLimits.hpp>
#include <VWShared/Packets/Core/PacketDispatcher.hpp>
#include <VWShared/Packets/Core/StructPayload.hpp>
#include <VWShared/Packets/Transport/VWKeepAlivePacket.hpp>

namespace vw::net {

using TicketPayload = packets::StructPayload<wire::UdpTicket>;

static_assert(sizeof(wire::UdpTicket) == packets::kDatagramTicketBytes);

std::optional<Datagram> Datagram::parse(ByteView bytes) {
    const auto ticket = TicketPayload::read_front(bytes);
    if (!ticket) {
        return std::nullopt;
    }
    return Datagram{UdpTicket{*ticket}, bytes.subspan(sizeof(*ticket))};
}

bool Datagram::is_keep_alive() const {
    using Dispatcher = packets::PacketDispatcher<packets::VWKeepAlivePacket>;
    return Dispatcher::dispatch(packets::Channel::Unreliable, frame, [](const auto&) {}) ==
           packets::DispatchResult::Handled;
}

ByteBuffer Datagram::to_bytes() const {
    ByteBuffer bytes;
    bytes.reserve(sizeof(wire::UdpTicket) + frame.size());
    TicketPayload::append(ticket.to_wire(), bytes);
    bytes.insert(bytes.end(), frame.begin(), frame.end());
    return bytes;
}

}  // namespace vw::net
