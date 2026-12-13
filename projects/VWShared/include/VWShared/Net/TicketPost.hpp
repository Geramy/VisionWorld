#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Net/Datagram.hpp>
#include <VWShared/Net/SocketAddress.hpp>
#include <VWShared/Net/UdpTicket.hpp>

#include <span>

namespace vw::net {

/// Sends frames with a ticket before them through `Datagrams`, see LinkTransport. If it has
///   void queue(const SocketAddress& to, ByteView head, ByteView body);
///   void flush();
/// as UdpSocket, it is cheaper to send many at once, and those that may wait do so.
template <typename Datagrams>
struct TicketPost {
    static constexpr bool kGathers = requires(Datagrams& datagrams) { datagrams.flush(); };

    static void send(Datagrams& datagrams, const SocketAddress& to, const UdpTicket& ticket, ByteView frame,
                     bool may_wait) {
        if constexpr (kGathers) {
            if (may_wait) {
                const auto head = ticket.to_wire();
                datagrams.queue(to, std::as_bytes(std::span{&head, 1}), frame);
                return;
            }
        }
        datagrams.send(to, Datagram{ticket, frame}.to_bytes());
    }

    static void flush(Datagrams& datagrams) {
        if constexpr (kGathers) {
            datagrams.flush();
        }
    }
};

}  // namespace vw::net
