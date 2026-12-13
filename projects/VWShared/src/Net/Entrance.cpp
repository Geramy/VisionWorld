#include <VWShared/Net/Entrance.hpp>

#include <VWShared/Packets/Transport/VWUdpTicketPacket.hpp>

namespace vw::net {

void Entrance::take_in_all(LinkTable& links, TimePoint now) {
    // Those who find no place wait in the system's queue.
    while (waiting_.has_room(now)) {
        auto arrived = listener_.accept_socket();
        if (!arrived) {
            return;
        }
        TcpConnection tcp{std::move(arrived->first)};
        const auto ticket = UdpTicket::random();
        if (!tcp.queue(packets::VWUdpTicketPacket{ticket}.to_frame())) {
            continue;
        }
        const PeerId peer{next_client_++};
        links.add(peer, PeerLink{std::move(tcp), arrived->second, ticket, now});
        if (const auto oldest = waiting_.add(peer, arrived->second, now)) {
            links.drop(*oldest);
        }
    }
}

}  // namespace vw::net
