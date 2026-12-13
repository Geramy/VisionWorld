#pragma once

#include <VWShared/Net/Datagram.hpp>
#include <VWShared/Net/Entrance.hpp>
#include <VWShared/Net/ITransport.hpp>
#include <VWShared/Net/LinkTable.hpp>
#include <VWShared/Net/LinkTimes.hpp>
#include <VWShared/Net/Message.hpp>
#include <VWShared/Packets/Transport/VWKeepAlivePacket.hpp>

#include <chrono>
#include <cstddef>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace vw::net {

/// CRTP base. Carries reliable frames over one TCP connection per client and the others in
/// datagrams. A ticket sent over TCP proves which client a datagram is from.
///
/// Datagrams provides, as UdpSocket does:
///   void send(const SocketAddress& to, ByteView datagram);
///   void receive(handler);    // calls handler(const SocketAddress&, ByteView)
///   void queue(const SocketAddress& to, ByteView head, ByteView body);    // if it is cheaper to
///   void flush();                                                         // send many at once
///   void wait(std::chrono::milliseconds timeout) const;
///   std::string host_of(const SocketAddress& tcp_peer) const;    // empty: cannot tell
///   static constexpr bool kKnowsDevices;    // if so, also device_of() as in NexusDatagrams
template <typename Derived, typename Datagrams>
class LinkTransport : public ITransport<Derived> {
public:
    static constexpr PeerId kServer{0};

    /// Sends what is queued now. Otherwise it leaves with the next poll().
    void flush() {
        if constexpr (kGathers) {
            datagrams_.flush();
        }
        links_.drop_if([](PeerId, PeerLink& link) { return !link.tcp().flush(); });
    }

    [[nodiscard]] std::size_t peer_count() const { return links_.ready_count(); }

    /// Where the peer's last datagram came from. Nothing when the peer is gone.
    [[nodiscard]] std::optional<SocketAddress> address_of(PeerId peer) {
        const auto* link = links_.find(peer);
        return link == nullptr ? std::nullopt : link->udp_address();
    }

protected:
    /// For a server, which takes in clients.
    LinkTransport(Datagrams datagrams, TcpListener listener, std::size_t max_clients,
                  const LinkTimes& times)
        : datagrams_(std::move(datagrams)),
          entrance_(std::move(listener)),
          max_clients_(max_clients),
          times_(times) {}

    /// For a client. `server` is where its datagrams go.
    LinkTransport(Datagrams datagrams, PeerLink link, const SocketAddress& server,
                  const LinkTimes& times)
        : datagrams_(std::move(datagrams)), max_clients_(1), times_(times) {
        link.set_udp_address(server);
        links_.add(kServer, std::move(link));
    }

    /// Returns once the server answers datagrams. Throws std::runtime_error when
    /// it does not, calling it `name`.
    void await_server(const std::string& name, TimePoint deadline) {
        while (Clock::now() < deadline) {
            receive();
            if (peer_count() > 0) {
                return;
            }
            if (links_.size() == 0) {
                throw std::runtime_error("the server at " + name + " is full");
            }
            datagrams_.wait(kPause);
        }
        throw std::runtime_error("the server at " + name +
                                 " does not answer over UDP. The network here may block it, or "
                                 "send it from another address than TCP");
    }

    [[nodiscard]] std::optional<UdpTicket> ticket_of(PeerId peer) {
        const auto* link = links_.find(peer);
        return link == nullptr ? std::nullopt : std::optional{link->ticket()};
    }

    [[nodiscard]] const Datagrams& datagrams() const { return datagrams_; }
    [[nodiscard]] const LinkTable& links() const { return links_; }

    /// For ITransport, and for a Derived that looks at them first.
    template <typename Handler>
    std::size_t do_poll(Handler& handler) {
        receive();
        const auto messages = std::exchange(inbox_, {});
        for (const auto& message : messages) {
            if (!refused_.contains(message.from)) {
                handler(message.from, message.channel, ByteView{message.frame});
            }
        }
        refused_.clear();
        return messages.size();
    }

    [[nodiscard]] std::vector<PeerId> do_take_departed() { return links_.take_departed(); }

private:
    friend class ITransport<Derived>;
    using Clock = std::chrono::steady_clock;

    /// How often a client that still waits for the first datagram asks again.
    static constexpr std::chrono::milliseconds kKnockInterval{100};
    static constexpr std::chrono::milliseconds kPause{5};
    static constexpr bool kGathers = requires(Datagrams& datagrams) { datagrams.flush(); };

    bool do_send(PeerId to, packets::Channel channel, ByteBuffer frame) {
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

    void do_drop(PeerId peer) {
        links_.drop(peer);
        refused_.insert(peer);
    }

    /// From the last datagram, as a tunnel hides where a TCP connection comes from.
    [[nodiscard]] std::string do_origin_of(PeerId peer) {
        const auto address = address_of(peer);
        return address ? address->host() : std::string{};
    }

    /// Who knows devices has a tunnel, which encrypts.
    [[nodiscard]] bool do_keeps_private(PeerId peer) {
        const auto way = address_of(peer);
        return way && (Datagrams::kKnowsDevices || way->is_private());
    }

    [[nodiscard]] std::optional<DeviceKey> do_device_of(PeerId peer) {
        const auto* link = links_.find(peer);
        return link == nullptr ? std::nullopt : link->device();
    }

    [[nodiscard]] std::vector<PeerId> do_take_arrived() { return links_.take_arrived(); }
    [[nodiscard]] std::size_t do_unsent_bytes(PeerId to) {
        auto* link = links_.find(to);
        // Whose line is gone shows at the next flush of all.
        return link != nullptr && link->tcp().flush() ? link->tcp().unsent_bytes() : 0;
    }

    [[nodiscard]] bool is_server() const { return entrance_.has_value(); }

    /// Moves everything that has arrived into the inbox, and finds out who is gone.
    void receive() {
        const auto now = Clock::now();
        if (entrance_) {
            entrance_->take_in(links_, datagrams_, now);
        }
        receive_tcp();
        datagrams_.receive([&](const auto& from, ByteView data) { take_datagram(from, data, now); });
        links_.drop_if([&](PeerId, const PeerLink& link) { return link.is_silent(now, times_); });
        show_presence(now);
        flush();
    }

    void receive_tcp() {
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

    void take_datagram(const SocketAddress& from, ByteView bytes, TimePoint now) {
        const auto datagram = Datagram::parse(bytes);
        const auto peer = datagram ? links_.owner_of(datagram->ticket) : std::nullopt;
        if (!peer) {
            return;
        }
        auto& link = *links_.find(*peer);
        if (!link.template may_come_from<Datagrams>(from)) {
            link.report_refusal(from);
            return;
        }
        if (!link.is_ready() && links_.ready_count() >= max_clients_) {
            links_.drop(*peer);
            return;
        }
        // Nobody is let in before it is known who they are. They knock again.
        if (is_server() && !link.is_ready() && !link.learn_device(datagrams_, from)) {
            return;
        }
        // Only the echo of its own sign of life shows a client that the server hears it.
        if (is_server() || !link.is_ready() || datagram->is_keep_alive()) {
            links_.heard_from(*peer, from, now);
        }
        if (!datagram->is_keep_alive()) {
            inbox_.push_back({*peer, packets::Channel::Unreliable,
                              {datagram->frame.begin(), datagram->frame.end()}});
        } else if (is_server()) {
            send_datagram(link, datagram->frame);
        }
    }

    /// A client shows now and then that it is still there.
    void show_presence(TimePoint now) {
        auto* server = is_server() ? nullptr : links_.find(kServer);
        if (server == nullptr || now < next_keep_alive_) {
            return;
        }
        next_keep_alive_ = now + (server->is_ready() ? times_.keep_alive_interval : kKnockInterval);
        send_datagram(*server, packets::VWKeepAlivePacket{}.to_frame());
    }

    void send_datagram(const PeerLink& link, ByteView frame) {
        if (!link.udp_address()) {
            return;
        }
        if constexpr (kGathers) {
            // A client has only one now and then, which should not wait.
            if (is_server()) {
                const auto ticket = link.ticket().to_wire();
                datagrams_.queue(*link.udp_address(), std::as_bytes(std::span{&ticket, 1}), frame);
                return;
            }
        }
        datagrams_.send(*link.udp_address(), Datagram{link.ticket(), frame}.to_bytes());
    }

    Datagrams datagrams_;
    std::optional<Entrance> entrance_;
    std::size_t max_clients_;
    LinkTimes times_;
    LinkTable links_;
    std::vector<Message> inbox_;
    /// Dropped from outside since the last poll(), which may still hold their frames.
    std::set<PeerId> refused_;
    TimePoint next_keep_alive_{};
};

}  // namespace vw::net
