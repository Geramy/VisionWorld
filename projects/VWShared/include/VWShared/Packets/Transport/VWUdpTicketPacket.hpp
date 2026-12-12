#pragma once

#include <VWShared/Net/UdpTicket.hpp>
#include <VWShared/Packets/Core/IVWTcpPacket.hpp>

namespace vw::packets {

/// The first thing a server sends over a new TCP connection: the ticket that
/// the client must put in its datagrams.
class VWUdpTicketPacket : public IVWTcpPacket<VWUdpTicketPacket> {
public:
    static constexpr PacketId kId = PacketId::UdpTicket;

    explicit VWUdpTicketPacket(const net::UdpTicket& ticket) : ticket_(ticket) {}

    [[nodiscard]] const net::UdpTicket& ticket() const { return ticket_; }

private:
    friend class IVWPacket<VWUdpTicketPacket>;

    [[nodiscard]] static std::optional<VWUdpTicketPacket> do_parse(ByteView payload);
    void do_write(ByteBuffer& out) const;

    net::UdpTicket ticket_;
};

}  // namespace vw::packets
