#pragma once

#include <VWShared/Core/DeviceKey.hpp>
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
        : tcp_(std::move(tcp)), ticket_(ticket), connected_at_(now), heard_at_(now) {}

    [[nodiscard]] TcpConnection& tcp() { return tcp_; }
    [[nodiscard]] const UdpTicket& ticket() const { return ticket_; }

    /// Where datagrams for the peer go, once known.
    [[nodiscard]] const std::optional<SocketAddress>& udp_address() const { return udp_address_; }
    void set_udp_address(const SocketAddress& address) { udp_address_ = address; }

    /// True once a datagram with the right ticket has come through.
    [[nodiscard]] bool is_ready() const { return is_ready_; }

    /// The device the peer is on, where the network can tell.
    [[nodiscard]] const std::optional<DeviceKey>& device() const { return device_; }

    /// Finds out which device sends from `from`. False while the network can tell, but
    /// has not done so yet.
    template <typename Datagrams>
    [[nodiscard]] bool learn_device(Datagrams& network, const SocketAddress& from) {
        if constexpr (Datagrams::kKnowsDevices) {
            device_ = network.device_of(from, connected_at_);
            return device_.has_value();
        }
        return true;
    }

    /// False for a datagram from another machine than before. The ticket is right, but
    /// nobody may lend theirs to a machine that has reached its limits.
    [[nodiscard]] bool may_come_from(const SocketAddress& from) const {
        return !is_ready_ || udp_address_->is_same_host(from);
    }

    /// A datagram with the right ticket came from `from`. Its port may change.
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
    std::optional<DeviceKey> device_;
    TimePoint connected_at_;
    TimePoint heard_at_;
    bool is_ready_ = false;
};

}  // namespace vw::net
