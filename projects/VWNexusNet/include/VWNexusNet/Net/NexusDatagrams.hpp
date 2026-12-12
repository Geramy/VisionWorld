#pragma once

#include <VWNexusNet/Net/NexusClient.hpp>

#include <VWShared/Core/Bytes.hpp>
#include <VWShared/Net/SocketAddress.hpp>

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

namespace vw::nexus {

/// Sends and receives datagrams at one port inside the tunnel. A datagram that
/// cannot leave soon is dropped, as the next one says it better.
class NexusDatagrams {
public:
    /// What waits for receive() at most. The rest is lost, as with a socket.
    static constexpr std::size_t kMaxWaiting = 4096;

    /// Throws std::runtime_error when the tunnel is closed.
    NexusDatagrams(NexusClient client, std::uint16_t port);
    /// At a port that nobody else uses, for a player.
    [[nodiscard]] static NexusDatagrams at_free_port(NexusClient client);

    NexusDatagrams(NexusDatagrams&&) noexcept = default;
    NexusDatagrams& operator=(NexusDatagrams&&) = delete;
    ~NexusDatagrams();

    void send(const net::SocketAddress& to, ByteView datagram);

    /// Calls `handler(from, bytes)` for each datagram that has arrived.
    template <typename Handler>
    void receive(Handler&& handler) {
        for (const auto& [from, bytes] : inbox_->take()) {
            handler(from, ByteView{bytes});
        }
    }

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
    };

    NexusClient client_;
    std::uint16_t port_;
    std::shared_ptr<Inbox> inbox_;
};

}  // namespace vw::nexus
