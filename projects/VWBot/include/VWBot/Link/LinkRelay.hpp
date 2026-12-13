#pragma once

#include <VWBot/Link/BadLink.hpp>
#include <VWBot/Link/LateQueue.hpp>
#include <VWShared/Net/SocketAddress.hpp>
#include <VWShared/Net/TcpConnection.hpp>
#include <VWShared/Net/TcpListener.hpp>
#include <VWShared/Net/UdpSocket.hpp>

#include <cstddef>
#include <cstdint>
#include <list>

namespace vw::bot {

/// Stands between a server and its players and makes every connection a bad one. Players
/// connect to the relay instead of the server, be it bots or the app.
class LinkRelay {
public:
    /// Throws std::system_error when `door` cannot be used. Port 0 means any that is free.
    [[nodiscard]] static LinkRelay open(const net::SocketAddress& door,
                                        const net::SocketAddress& server,
                                        const LinkQuality& quality, std::uint32_t seed);

    /// Passes on what is due. Call it about every millisecond.
    void carry(TimePoint now);

    [[nodiscard]] std::uint16_t port() const { return listener_.port(); }
    [[nodiscard]] std::size_t connection_count() const { return streams_.size(); }

private:
    LinkRelay(net::TcpListener listener, net::UdpSocket door, const net::SocketAddress& server,
              const LinkQuality& quality, std::uint32_t seed);

    struct Way {
        Way(const LinkQuality& quality, std::uint32_t seed, TimePoint start)
            : link(quality, seed, start) {}
        BadLink link;
        LateQueue<ByteBuffer> queue;
    };
    struct Stream {
        net::TcpConnection player;
        net::TcpConnection server;
        Way to_server;
        Way to_player;
    };
    struct Datagrams {
        net::SocketAddress player;
        net::UdpSocket socket;
        Way to_server;
        Way to_player;
    };

    void accept(TimePoint now);
    [[nodiscard]] Datagrams& datagrams_of(const net::SocketAddress& player, TimePoint now);

    net::SocketAddress server_;
    LinkQuality quality_;
    std::uint32_t next_seed_;
    net::TcpListener listener_;
    net::UdpSocket door_;
    std::list<Stream> streams_;
    std::list<Datagrams> datagrams_;
};

}  // namespace vw::bot
