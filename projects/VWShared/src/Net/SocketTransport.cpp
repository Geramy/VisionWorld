#include <VWShared/Net/SocketTransport.hpp>

#include <VWShared/Net/Datagram.hpp>
#include <VWShared/Packets/Core/PacketDispatcher.hpp>
#include <VWShared/Packets/Transport/VWKeepAlivePacket.hpp>
#include <VWShared/Packets/Transport/VWUdpTicketPacket.hpp>

#include <algorithm>
#include <stdexcept>

namespace vw::net {
namespace {

using std::chrono::milliseconds;
using Clock = std::chrono::steady_clock;

/// How often a client that still waits for the server's first datagram asks again.
constexpr milliseconds kKnockInterval{100};
constexpr milliseconds kPause{5};

milliseconds until(TimePoint deadline) {
    return std::chrono::duration_cast<milliseconds>(deadline - Clock::now());
}

bool is_keep_alive(ByteView frame) {
    using Dispatcher = packets::PacketDispatcher<packets::VWKeepAlivePacket>;
    return Dispatcher::dispatch(packets::Channel::Unreliable, frame, [](const auto&) {}) ==
           packets::DispatchResult::Handled;
}

/// Nothing when the server does not send one in time.
std::optional<UdpTicket> receive_ticket(TcpConnection& tcp, TimePoint deadline) {
    using Dispatcher = packets::PacketDispatcher<packets::VWUdpTicketPacket>;
    std::optional<UdpTicket> ticket;
    auto is_open = true;
    while (!ticket && is_open && Clock::now() < deadline) {
        tcp.wait(until(deadline));
        is_open = tcp.receive([&](const ByteBuffer& frame) {
            Dispatcher::dispatch(packets::Channel::Reliable, frame,
                                 [&](const auto& packet) { ticket = packet.ticket(); });
        });
    }
    return is_open ? ticket : std::nullopt;
}

}  // namespace

SocketTransport SocketTransport::listen(const std::string& address, std::uint16_t port,
                                        std::size_t max_clients, const LinkTimes& times) {
    // A port that is free for TCP may be taken for UDP. When any port will do,
    // another one is worth a try.
    constexpr int kAttempts = 16;
    const auto where = SocketAddress::resolve(address, port).front();
    for (auto attempt = 1;; ++attempt) {
        try {
            TcpListener listener{where};
            auto udp = UdpSocket::bound_to(where.with_port(listener.port()));
            return {std::move(udp), std::move(listener), max_clients, times};
        } catch (const std::runtime_error& error) {
            if (port != 0 || attempt == kAttempts) {
                throw std::runtime_error("cannot listen on " + address + ":" +
                                         std::to_string(port) + ": " + error.what());
            }
        }
    }
}

SocketTransport SocketTransport::connect(const std::string& address, std::uint16_t port,
                                         milliseconds timeout, const LinkTimes& times) {
    const auto deadline = Clock::now() + timeout;
    const auto server = address + ":" + std::to_string(port);
    const auto candidates = SocketAddress::resolve(address, port);
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        // An address that swallows everything must leave time for the next one.
        const auto share = until(deadline) / static_cast<milliseconds::rep>(candidates.size() - i);
        const auto give_up_at = Clock::now() + share;
        auto tcp = TcpConnection::open(candidates[i], share);
        const auto ticket = tcp ? receive_ticket(*tcp, give_up_at) : std::nullopt;
        if (!ticket) {
            continue;
        }

        SocketTransport transport{UdpSocket::towards(candidates[i]), std::nullopt, 1, times};
        PeerLink link{std::move(*tcp), *ticket, Clock::now()};
        link.set_udp_address(candidates[i]);
        transport.links_.add(kServer, std::move(link));
        while (Clock::now() < deadline) {
            transport.receive();
            if (transport.peer_count() > 0) {
                return transport;
            }
            if (transport.links_.size() == 0) {
                throw std::runtime_error("the server at " + server + " is full");
            }
            transport.udp_.wait(kPause);
        }
        throw std::runtime_error("the server at " + server + " does not answer over UDP");
    }
    throw std::runtime_error("no server answers at " + server);
}

void SocketTransport::flush() {
    links_.drop_if([](PeerId, PeerLink& link) { return !link.tcp().flush(); });
}

bool SocketTransport::do_send(PeerId to, packets::Channel channel, ByteBuffer frame) {
    auto* link = links_.find(to);
    if (link == nullptr || !link->is_ready()) {
        return false;
    }
    if (channel == packets::Channel::Unreliable) {
        send_datagram(*link, frame);
        return true;
    }
    if (!link->tcp().queue(frame)) {
        links_.drop(to);
        return false;
    }
    return true;
}

void SocketTransport::receive() {
    const auto now = Clock::now();
    accept_clients(now);
    receive_tcp();
    receive_udp(now);
    drop_silent(now);
    show_presence(now);
    flush();
}

void SocketTransport::accept_clients(TimePoint now) {
    // Those who find no place wait in the system's queue.
    while (is_server() && links_.size() < max_clients_ + kMaxJoining) {
        auto tcp = listener_->accept();
        if (!tcp) {
            return;
        }
        const auto ticket = UdpTicket::random();
        if (tcp->queue(packets::VWUdpTicketPacket{ticket}.to_frame())) {
            links_.add(PeerId{next_client_++}, PeerLink{std::move(*tcp), ticket, now});
        }
    }
}

void SocketTransport::receive_tcp() {
    links_.drop_if([this](PeerId peer, PeerLink& link) {
        // A client has nothing to say before it is let in.
        const auto is_expected = link.is_ready() || !is_server();
        auto spoke_early = false;
        const auto is_open = link.tcp().receive([&](ByteBuffer frame) {
            spoke_early = !is_expected;
            if (is_expected) {
                inbox_.push_back({peer, packets::Channel::Reliable, std::move(frame)});
            }
        });
        return !is_open || spoke_early;
    });
}

void SocketTransport::receive_udp(TimePoint now) {
    udp_.receive([&](const SocketAddress& from, ByteView bytes) {
        take_datagram(from, bytes, now);
    });
}

void SocketTransport::take_datagram(const SocketAddress& from, ByteView bytes, TimePoint now) {
    const auto datagram = Datagram::parse(bytes);
    const auto peer = datagram ? links_.owner_of(datagram->ticket) : std::nullopt;
    if (!peer) {
        return;
    }
    auto& link = *links_.find(*peer);
    if (!link.is_ready() && links_.ready_count() >= max_clients_) {
        links_.drop(*peer);
        return;
    }
    links_.heard_from(link, from, now);

    if (!is_keep_alive(datagram->frame)) {
        inbox_.push_back({*peer, packets::Channel::Unreliable,
                          {datagram->frame.begin(), datagram->frame.end()}});
    } else if (is_server()) {
        send_datagram(link, datagram->frame);
    }
}

void SocketTransport::drop_silent(TimePoint now) {
    links_.drop_if([&](PeerId, const PeerLink& link) { return link.is_silent(now, times_); });
}

void SocketTransport::show_presence(TimePoint now) {
    auto* server = is_server() ? nullptr : links_.find(kServer);
    if (server == nullptr || now < next_keep_alive_) {
        return;
    }
    next_keep_alive_ = now + (server->is_ready() ? times_.keep_alive_interval : kKnockInterval);
    send_datagram(*server, packets::VWKeepAlivePacket{}.to_frame());
}

void SocketTransport::send_datagram(const PeerLink& link, ByteView frame) {
    if (link.udp_address()) {
        udp_.send(*link.udp_address(), Datagram{link.ticket(), frame}.to_bytes());
    }
}

}  // namespace vw::net
