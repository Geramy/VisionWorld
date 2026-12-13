#pragma once

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Net/DatagramBatch.hpp>
#include <VWShared/Net/Socket.hpp>
#include <VWShared/Packets/Core/FrameLimits.hpp>

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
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
    void queue(const SocketAddress& to, ByteView head, ByteView body) { batch_.add(to, head, body); }
    void flush() { batch_.send(socket_.descriptor()); }

    /// Calls `handler(from, bytes)` for each datagram that has arrived. The
    /// bytes are valid only during the call.
    template <typename Handler>
    void receive(Handler&& handler) {
        // One byte more than allowed shows which ones are too long.
        std::array<std::byte, packets::kMaxDatagramBytes + 1> buffer;
        for (std::size_t count = 0; count < kMaxReceivedAtOnce; ++count) {
            std::optional<std::size_t> size;
            const auto from = SocketAddress::filled_by([&](sockaddr* address, socklen_t* length) {
                size = receive_one(buffer, address, length);
            });
            if (!size) {
                return;
            }
            if (*size <= packets::kMaxDatagramBytes) {
                handler(from, ByteView{buffer}.first(*size));
            }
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

    /// The size of the next datagram, if there is one.
    [[nodiscard]] std::optional<std::size_t> receive_one(std::span<std::byte> buffer,
                                                         sockaddr* from, socklen_t* length);

    Socket socket_;
    DatagramBatch batch_;
};

}  // namespace vw::net
