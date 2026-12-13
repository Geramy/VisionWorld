#pragma once

#include <VWNexusNet/Net/DeviceDirectory.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Net/Outbox.hpp>
#include <VWShared/Net/SocketAddress.hpp>

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace vw::nexus {

/// Sends and receives datagrams at one port inside the tunnel. A datagram that
/// cannot leave soon is dropped, as the next one says it better.
class NexusDatagrams {
public:
    /// What waits for receive() at most. The rest is lost, as with a socket.
    static constexpr std::size_t kMaxWaiting = 4096;
    static constexpr bool kKnowsDevices = true;

    /// Of `max_from_one` address at most, so that a loud one does not push out the others.
    /// Throws std::runtime_error when the tunnel is closed.
    NexusDatagrams(NexusClient client, std::uint16_t port, std::size_t max_from_one = kMaxWaiting);
    /// For a server, which wants to know who its players are.
    [[nodiscard]] static NexusDatagrams that_know_devices(NexusClient client, std::uint16_t port);
    /// At a port that nobody else uses, for a player.
    [[nodiscard]] static NexusDatagrams at_free_port(NexusClient client);

    NexusDatagrams(NexusDatagrams&&) noexcept = default;
    NexusDatagrams& operator=(NexusDatagrams&&) = delete;
    ~NexusDatagrams();

    void send(const net::SocketAddress& to, ByteView datagram);
    /// The same for `head` and then `body`, but only with the next flush(). The tunnel takes
    /// one at a time, so many leave in a thread of their own.
    void queue(const net::SocketAddress& to, ByteView head, ByteView body) { outbox_.add(to, head, body); }
    void flush() { outbox_.flush(); }

    /// Calls `handler(from, bytes)` for each datagram that has arrived.
    template <typename Handler>
    void receive(Handler&& handler) {
        for (const auto& [from, bytes] : inbox_->take()) {
            handler(from, ByteView{bytes});
        }
    }

    /// The device that sends from an address, as Nexus says after `since`. Takes a
    /// moment, so it may need to be asked again.
    [[nodiscard]] std::optional<DeviceKey> device_of(const net::SocketAddress& from,
                                                     std::chrono::steady_clock::time_point since);

    /// What Nexus knows about the device at an address. For a server; see DeviceDirectory.
    [[nodiscard]] std::optional<lnsdk::MeshPeer> member_at(TunnelAddress address) const;

    /// The tunnel address of the device behind a TCP connection to this port, which
    /// the socket itself shows as one from this machine. Empty until the tunnel has
    /// said so, at the latest with the first byte.
    [[nodiscard]] std::string host_of(const net::SocketAddress& tcp_peer) const;

    /// Waits until something arrives. May return early.
    void wait(std::chrono::milliseconds timeout) const;

private:
    using Arrived = std::pair<net::SocketAddress, ByteBuffer>;

    /// The tunnel's own thread fills it.
    struct Inbox {
        [[nodiscard]] std::vector<Arrived> take();

        std::mutex mutex;
        std::condition_variable has_some;
        std::vector<Arrived> waiting;
        /// How many of them came from each address.
        std::map<std::uint32_t, std::size_t> shares;
    };

    NexusClient client_;
    std::uint16_t port_;
    std::unique_ptr<DeviceDirectory> devices_;
    std::shared_ptr<Inbox> inbox_;
    net::Outbox outbox_;
};

}  // namespace vw::nexus
