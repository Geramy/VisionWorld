#pragma once

#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Net/LinkTable.hpp>
#include <VWShared/Net/LinkTimes.hpp>
#include <VWShared/Net/Message.hpp>
#include <VWShared/Net/TcpListener.hpp>
#include <VWShared/Net/UdpSocket.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::net {

/// Carries reliable frames over one TCP connection per client and the others
/// over UDP. A ticket sent over TCP proves which client a datagram is from.
///
/// Nothing is encrypted and nobody proves who they are. That is the job of the
/// WireGuard tunnel the sockets run through.
class SocketTransport : public ITransport<SocketTransport> {
public:
    static constexpr PeerId kServer{0};

    /// Connections that have not shown their ticket yet, besides `max_clients`.
    static constexpr std::size_t kMaxJoining = 64;

    /// Waits for clients, over TCP and UDP on the same port. Port 0 picks a free
    /// one, and address "::" takes IPv4 clients too. Throws std::runtime_error
    /// when the address cannot be used.
    [[nodiscard]] static SocketTransport listen(const std::string& address, std::uint16_t port,
                                                std::size_t max_clients,
                                                const LinkTimes& times = {});

    /// Connects to a server, which is then the peer kServer. Throws
    /// std::runtime_error when it does not answer in time.
    [[nodiscard]] static SocketTransport connect(const std::string& address, std::uint16_t port,
                                                 std::chrono::milliseconds timeout,
                                                 const LinkTimes& times = {});

    /// Sends what is queued now. Otherwise it leaves with the next poll().
    void flush();

    [[nodiscard]] std::uint16_t port() const { return udp_.port(); }
    [[nodiscard]] std::size_t peer_count() const { return links_.ready_count(); }

private:
    friend class ITransport<SocketTransport>;

    SocketTransport(UdpSocket udp, std::optional<TcpListener> listener, std::size_t max_clients,
                    const LinkTimes& times)
        : udp_(std::move(udp)),
          listener_(std::move(listener)),
          max_clients_(max_clients),
          times_(times) {}

    bool do_send(PeerId to, packets::Channel channel, ByteBuffer frame);

    template <typename Handler>
    std::size_t do_poll(Handler& handler) {
        receive();
        const auto messages = std::exchange(inbox_, {});
        for (const auto& message : messages) {
            handler(message.from, message.channel, ByteView{message.frame});
        }
        return messages.size();
    }

    [[nodiscard]] std::vector<PeerId> do_take_departed() { return links_.take_departed(); }

    [[nodiscard]] std::size_t do_unsent_bytes(PeerId to) {
        auto* link = links_.find(to);
        return link == nullptr ? 0 : link->tcp().unsent_bytes();
    }

    [[nodiscard]] bool is_server() const { return listener_.has_value(); }

    /// Moves everything that has arrived into the inbox, and finds out who is gone.
    void receive();
    void accept_clients(TimePoint now);
    void receive_tcp();
    void receive_udp(TimePoint now);
    void take_datagram(const SocketAddress& from, ByteView bytes, TimePoint now);
    void drop_silent(TimePoint now);
    void show_presence(TimePoint now);
    void send_datagram(const PeerLink& link, ByteView frame);

    UdpSocket udp_;
    std::optional<TcpListener> listener_;
    std::size_t max_clients_;
    LinkTimes times_;
    LinkTable links_;
    std::vector<Message> inbox_;
    /// Never reused, so a newcomer cannot be taken for someone who left.
    std::uint64_t next_client_ = 1;
    TimePoint next_keep_alive_{};
};

}  // namespace vw::net
