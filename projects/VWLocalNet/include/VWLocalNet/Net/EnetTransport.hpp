#pragma once

#include <VWShared/Net/ITransport.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

struct _ENetHost;
struct _ENetPeer;

namespace vw::net {

/// Carries frames over UDP on one machine or a trusted local network, for
/// development. Nothing is encrypted and nobody proves who they are, so a
/// released app must not link it.
class EnetTransport : public ITransport<EnetTransport> {
public:
    static constexpr PeerId kServer{0};

    /// Waits for clients. Port 0 picks a free one. Throws std::runtime_error when
    /// the address cannot be used.
    [[nodiscard]] static EnetTransport listen(const std::string& address, std::uint16_t port,
                                              std::size_t max_clients);

    /// Connects to a server, which is then the peer kServer. Throws
    /// std::runtime_error when it does not answer in time.
    [[nodiscard]] static EnetTransport connect(const std::string& address, std::uint16_t port,
                                               std::chrono::milliseconds timeout);

    /// Sends what is queued now. Otherwise it leaves with the next poll().
    void flush();

    [[nodiscard]] std::uint16_t port() const;
    [[nodiscard]] std::size_t peer_count() const { return peers_.size(); }

private:
    friend class ITransport<EnetTransport>;

    struct HostCloser {
        void operator()(_ENetHost* host) const;
    };
    using Host = std::unique_ptr<_ENetHost, HostCloser>;

    struct Message {
        PeerId from;
        packets::Channel channel;
        ByteBuffer frame;
    };

    explicit EnetTransport(Host host) : host_(std::move(host)) {}

    bool do_send(PeerId to, packets::Channel channel, ByteBuffer frame);

    template <typename Handler>
    std::size_t do_poll(Handler& handler) {
        std::size_t count = 0;
        while (const auto message = next_message()) {
            handler(message->from, message->channel, ByteView{message->frame});
            ++count;
        }
        return count;
    }

    [[nodiscard]] std::vector<PeerId> do_take_departed() { return std::exchange(departed_, {}); }

    /// Also handles peers that come and go.
    [[nodiscard]] std::optional<Message> next_message();
    void add_peer(_ENetPeer& peer, PeerId id);
    [[nodiscard]] static PeerId id_of(const _ENetPeer& peer);

    Host host_;
    std::map<PeerId, _ENetPeer*> peers_;
    std::vector<PeerId> departed_;
    /// Never reused, so a newcomer cannot be taken for someone who left.
    std::uint64_t next_client_ = 1;
};

}  // namespace vw::net
