#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Net/ArrivedDatagrams.hpp>
#include <VWShared/Net/Outbox.hpp>
#include <VWShared/Net/Socket.hpp>
#include <VWShared/Packets/Core/FrameLimits.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>

namespace vw::net {

/// Sends and receives datagrams.
class UdpSocket {
public:
    /// One call to receive() takes in at most this many, so that a flood cannot
    /// stop the world.
    static constexpr std::size_t kMaxReceivedAtOnce = 4096;

    /// A bare socket cannot tell who is at the other end.
    static constexpr bool kKnowsDevices = false;

    /// On a free port, for talking to `server`. Throws std::system_error.
    [[nodiscard]] static UdpSocket towards(const SocketAddress& server);

    /// Throws std::system_error when the address cannot be used.
    [[nodiscard]] static UdpSocket bound_to(const SocketAddress& address);

    /// The datagram is lost when the system has no room for it.
    void send(const SocketAddress& to, ByteView datagram);
    /// The same for `head` and then `body`, but only with the next flush().
    void queue(const SocketAddress& to, ByteView head, ByteView body) { outbox_.add(to, head, body); }
    void flush() { outbox_.flush(); }

    /// Calls `handler(from, bytes)` for each datagram that has arrived. The
    /// bytes are valid only during the call.
    template <typename Handler>
    void receive(Handler&& handler) {
        ArrivedDatagrams arrived;
        for (std::size_t total = 0; total < kMaxReceivedAtOnce;) {
            const auto count = arrived.take(socket_.descriptor());
            for (std::size_t i = 0; i < count; ++i) {
                const auto bytes = arrived.bytes(i);
                if (bytes.size() <= packets::kMaxDatagramBytes) {
                    handler(arrived.from(i), bytes);
                }
            }
            if (count < ArrivedDatagrams::kMost) {
                return;
            }
            total += count;
        }
    }

    /// The host at the other end of a TCP connection to the same port. Empty for this
    /// machine, as its programs cannot be told apart.
    [[nodiscard]] std::string host_of(const SocketAddress& tcp_peer) const {
        return tcp_peer.is_loopback() ? std::string{} : tcp_peer.host();
    }

    [[nodiscard]] std::uint16_t port() const { return socket_.local_address().port(); }

    /// Waits until something arrives. May return early.
    void wait(std::chrono::milliseconds timeout) const;

private:
    explicit UdpSocket(Socket socket);

    Socket socket_;
    /// The last one, as it uses the socket.
    Outbox outbox_;
};

}  // namespace vw::net
