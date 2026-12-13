#include <VWBot/Link/LinkRelay.hpp>

#include <algorithm>
#include <chrono>
#include <system_error>
#include <utility>

namespace vw::bot {
namespace {

/// False when one side is gone.
template <typename Way>
bool pass_frames(net::TcpConnection& from, net::TcpConnection& to, Way& way, TimePoint now) {
    auto is_there = from.receive([&](ByteBuffer frame) {
        way.queue.hold(way.link.stream_arrives(now), std::move(frame));
    });
    while (const auto frame = way.queue.take(now)) {
        is_there = to.queue(*frame) && is_there;
    }
    return to.flush() && is_there;
}

}  // namespace

LinkRelay LinkRelay::open(const net::SocketAddress& door, const net::SocketAddress& server,
                          const LinkQuality& quality, std::uint32_t seed) {
    // A port that is free for TCP may be taken for UDP.
    constexpr int kAttempts = 16;
    for (auto attempt = 1;; ++attempt) {
        try {
            net::TcpListener listener{door};
            auto datagrams = net::UdpSocket::bound_to(door.with_port(listener.port()));
            return {std::move(listener), std::move(datagrams), server, quality, seed};
        } catch (const std::system_error&) {
            if (door.port() != 0 || attempt == kAttempts) {
                throw;
            }
        }
    }
}

LinkRelay::LinkRelay(net::TcpListener listener, net::UdpSocket door,
                     const net::SocketAddress& server, const LinkQuality& quality,
                     std::uint32_t seed)
    : server_(server),
      quality_(quality),
      next_seed_(seed),
      listener_(std::move(listener)),
      door_(std::move(door)) {}

void LinkRelay::carry(TimePoint now) {
    accept(now);
    std::erase_if(streams_, [now](Stream& stream) {
        return !pass_frames(stream.player, stream.server, stream.to_server, now) ||
               !pass_frames(stream.server, stream.player, stream.to_player, now);
    });

    door_.receive([&](const net::SocketAddress& from, ByteView bytes) {
        auto& way = datagrams_of(from, now).to_server;
        way.queue.hold(way.link.datagram_arrives(now), {bytes.begin(), bytes.end()});
    });
    for (auto& datagrams : datagrams_) {
        auto& back = datagrams.to_player;
        datagrams.socket.receive([&](const net::SocketAddress&, ByteView bytes) {
            back.queue.hold(back.link.datagram_arrives(now), {bytes.begin(), bytes.end()});
        });
        while (const auto bytes = datagrams.to_server.queue.take(now)) {
            datagrams.socket.send(server_, *bytes);
        }
        while (const auto bytes = back.queue.take(now)) {
            door_.send(datagrams.player, *bytes);
        }
    }
}

void LinkRelay::accept(TimePoint now) {
    constexpr std::chrono::seconds kPatience{1};
    while (auto arrival = listener_.accept_socket()) {
        // Without a server the player's connection ends here, as it would there.
        if (auto server = net::TcpConnection::open(server_, kPatience)) {
            const auto seed = next_seed_;
            next_seed_ += 2;
            streams_.push_back({net::TcpConnection{std::move(arrival->first)}, *std::move(server),
                                Way{quality_, seed, now}, Way{quality_, seed + 1, now}});
        }
    }
}

LinkRelay::Datagrams& LinkRelay::datagrams_of(const net::SocketAddress& player, TimePoint now) {
    const auto known = std::ranges::find_if(datagrams_, [&](const Datagrams& datagrams) {
        return datagrams.player.port() == player.port() && datagrams.player.is_same_host(player);
    });
    if (known != datagrams_.end()) {
        return *known;
    }
    const auto seed = next_seed_;
    next_seed_ += 2;
    datagrams_.push_back({player, net::UdpSocket::towards(server_), Way{quality_, seed, now},
                          Way{quality_, seed + 1, now}});
    return datagrams_.back();
}

}  // namespace vw::bot
