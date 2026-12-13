#include <VWShared/Net/LinkHandshake.hpp>

#include <VWShared/Packets/Core/PacketDispatcher.hpp>
#include <VWShared/Packets/Transport/VWUdpTicketPacket.hpp>

#include <utility>

namespace vw::net {

std::optional<PeerLink> LinkHandshake::with(const SocketAddress& server,
                                            std::chrono::milliseconds timeout) {
    using Clock = std::chrono::steady_clock;
    using Dispatcher = packets::PacketDispatcher<packets::VWUdpTicketPacket>;

    const auto deadline = Clock::now() + timeout;
    auto tcp = TcpConnection::open(server, timeout);
    std::optional<UdpTicket> ticket;
    auto is_open = tcp.has_value();
    while (!ticket && is_open && Clock::now() < deadline) {
        tcp->wait(std::chrono::duration_cast<std::chrono::milliseconds>(deadline - Clock::now()));
        is_open = tcp->receive([&](const ByteBuffer& frame) {
            Dispatcher::dispatch(packets::Channel::Reliable, frame,
                                 [&](const auto& packet) { ticket = packet.ticket(); });
        });
    }
    if (!is_open || !ticket) {
        return std::nullopt;
    }
    return PeerLink{std::move(*tcp), server, *ticket, Clock::now()};
}

}  // namespace vw::net
