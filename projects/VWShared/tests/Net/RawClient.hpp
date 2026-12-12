#pragma once

#include <VWShared/Net/Datagram.hpp>
#include <VWShared/Net/FrameReader.hpp>
#include <VWShared/Net/Socket.hpp>
#include <VWShared/Net/UdpSocket.hpp>
#include <VWShared/Packets/Transport/VWKeepAlivePacket.hpp>
#include <VWShared/Packets/Transport/VWUdpTicketPacket.hpp>

#include <poll.h>

#include <array>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <optional>
#include <stdexcept>

namespace vw::net {

/// Speaks to a server byte by byte, so that it can break every rule.
class RawClient {
public:
    explicit RawClient(std::uint16_t port)
        : server_(SocketAddress::resolve("127.0.0.1", port).front()),
          tcp_(Socket::open(AF_INET, SOCK_STREAM)),
          udp_(UdpSocket::towards(server_)) {
        ::connect(tcp_.descriptor(), server_.data(), server_.size());
        tcp_.wait_for(POLLOUT, std::chrono::milliseconds{1'000});
    }

    void send_tcp(ByteView bytes) {
        if (::send(tcp_.descriptor(), bytes.data(), bytes.size(), 0) !=
            static_cast<ssize_t>(bytes.size())) {
            throw std::runtime_error("the test could not send");
        }
    }

    void send_frame(ByteView frame) {
        ByteBuffer stream;
        FrameReader::append(frame, stream);
        send_tcp(stream);
    }

    void send_udp(ByteView bytes) { udp_.send(server_, bytes); }

    void send_udp(const UdpTicket& ticket, ByteView frame) {
        send_udp(Datagram{ticket, frame}.to_bytes());
    }

    void show(const UdpTicket& ticket) {
        send_udp(ticket, packets::VWKeepAlivePacket{}.to_frame());
    }

    /// The ticket, once the server has sent it.
    [[nodiscard]] const std::optional<UdpTicket>& ticket() {
        read();
        if (const auto frame = reader_.next()) {
            ticket_ = packets::VWUdpTicketPacket::parse(ByteView{*frame}.subspan(1))->ticket();
        }
        return ticket_;
    }

    [[nodiscard]] bool is_closed_by_server() {
        read();
        return is_closed_;
    }

    /// Ends the connection the way a crashed machine does after its restart.
    void reset() {
        const linger at_once{1, 0};
        ::setsockopt(tcp_.descriptor(), SOL_SOCKET, SO_LINGER, &at_once, sizeof(at_once));
        tcp_ = Socket::open(AF_INET, SOCK_STREAM);
    }

private:
    void read() {
        std::array<std::byte, 1024> buffer;
        const auto size = ::recv(tcp_.descriptor(), buffer.data(), buffer.size(), 0);
        if (size > 0) {
            reader_.push(ByteView{buffer}.first(static_cast<std::size_t>(size)));
        } else if (size == 0 || (errno != EAGAIN && errno != EWOULDBLOCK)) {
            is_closed_ = true;
        }
    }

    SocketAddress server_;
    Socket tcp_;
    UdpSocket udp_;
    FrameReader reader_;
    std::optional<UdpTicket> ticket_;
    bool is_closed_ = false;
};

}  // namespace vw::net
