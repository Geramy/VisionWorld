#pragma once

#include <VWShared/Core/TickClock.hpp>
#include <VWShared/Net/LinkTimes.hpp>
#include <VWShared/Net/SocketAddress.hpp>
#include <VWShared/Net/TcpConnection.hpp>
#include <VWShared/Net/UdpTicket.hpp>

#include <optional>
#include <utility>

namespace vw::net {

/// The TCP connection and the UDP path to one peer.
class PeerLink {
public:
    PeerLink(TcpConnection tcp, const UdpTicket& ticket, TimePoint now)
        : tcp_(std::move(tcp)), ticket_(ticket), heard_at_(now) {}

    [[nodiscard]] TcpConnection& tcp() { return tcp_; }
    [[nodiscard]] const UdpTicket& ticket() const { return ticket_; }

    /// Where datagrams for the peer go, once known.
    [[nodiscard]] const std::optional<SocketAddress>& udp_address() const { return udp_address_; }
    void set_udp_address(const SocketAddress& address) { udp_address_ = address; }

    /// True once a datagram with the right ticket has come through.
    [[nodiscard]] bool is_ready() const { return is_ready_; }

    /// A datagram with the right ticket came from `from`. The ticket says who the
    /// peer is, so its address may change.
    void heard_from(const SocketAddress& from, TimePoint now) {
        udp_address_ = from;
        heard_at_ = now;
        is_ready_ = true;
    }

    [[nodiscard]] bool is_silent(TimePoint now, const LinkTimes& times) const {
        return now - heard_at_ > (is_ready_ ? times.silence_limit : times.joining_limit);
    }

private:
    TcpConnection tcp_;
    UdpTicket ticket_;
    std::optional<SocketAddress> udp_address_;
    TimePoint heard_at_;
    bool is_ready_ = false;
};

}  // namespace vw::net
