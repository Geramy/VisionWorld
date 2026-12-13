#include <VWNexusNet/Net/NexusDatagrams.hpp>

#include <VWShared/Packets/Core/FrameLimits.hpp>

#include <atomic>
#include <stdexcept>

namespace vw::nexus {
namespace {

void pass_on(const NexusClient& client, std::uint16_t port, const net::SocketAddress& to, ByteView datagram) {
    if (const auto address = to.ipv4()) {
        client->udp_send(port, *address, to.port(),
                         {reinterpret_cast<const std::uint8_t*>(datagram.data()), datagram.size()});
    }
}

}  // namespace

NexusDatagrams::NexusDatagrams(NexusClient client, std::uint16_t port, std::size_t max_from_one)
    : client_(std::move(client)),
      port_(port),
      inbox_(std::make_shared<Inbox>()),
      outbox_([client = client_, port](net::DatagramBatch& batch) {
          batch.for_each([&](const auto& to, ByteView datagram) { pass_on(client, port, to, datagram); });
          batch.clear();
      }) {
    const auto is_bound = client_->udp_bind(
        port, [inbox = inbox_, max_from_one](std::uint32_t address, std::uint16_t from_port,
                                             std::span<const std::uint8_t> payload) {
            if (payload.size() > packets::kMaxDatagramBytes) {
                return;
            }
            const auto bytes = std::as_bytes(payload);
            const std::scoped_lock lock{inbox->mutex};
            if (inbox->waiting.size() < kMaxWaiting && inbox->shares[address] < max_from_one) {
                ++inbox->shares[address];
                inbox->waiting.emplace_back(net::SocketAddress::from_ipv4(address, from_port),
                                            ByteBuffer{bytes.begin(), bytes.end()});
                inbox->has_some.notify_one();
            }
        });
    if (!is_bound) {
        throw std::runtime_error("the tunnel is closed");
    }
}

NexusDatagrams NexusDatagrams::that_know_devices(NexusClient client, std::uint16_t port) {
    NexusDatagrams datagrams{client, port};
    datagrams.devices_ = std::make_unique<DeviceDirectory>(std::move(client));
    return datagrams;
}

NexusDatagrams NexusDatagrams::at_free_port(NexusClient client) {
    constexpr std::uint16_t kFirst = 49'152;
    constexpr std::uint16_t kCount = 16'384;
    static std::atomic<std::uint16_t> next = 0;
    return {std::move(client), static_cast<std::uint16_t>(kFirst + next++ % kCount)};
}

NexusDatagrams::~NexusDatagrams() {
    if (client_) {
        outbox_.finish();
        client_->udp_bind(port_, {});
    }
}

void NexusDatagrams::send(const net::SocketAddress& to, ByteView datagram) {
    pass_on(client_, port_, to, datagram);
}

std::optional<DeviceKey> NexusDatagrams::device_of(const net::SocketAddress& from,
                                                   std::chrono::steady_clock::time_point since) {
    const auto address = from.ipv4();
    return devices_ && address ? devices_->at(TunnelAddress{*address}, since) : std::nullopt;
}

std::optional<lnsdk::MeshPeer> NexusDatagrams::member_at(TunnelAddress address) const {
    return devices_ ? devices_->member_at(address) : std::nullopt;
}

std::string NexusDatagrams::host_of(const net::SocketAddress& tcp_peer) const {
    return client_->exposed_connection_source(port_, tcp_peer.port());
}

void NexusDatagrams::wait(std::chrono::milliseconds timeout) const {
    std::unique_lock lock{inbox_->mutex};
    inbox_->has_some.wait_for(lock, timeout, [this] { return !inbox_->waiting.empty(); });
}

std::vector<NexusDatagrams::Arrived> NexusDatagrams::Inbox::take() {
    const std::scoped_lock lock{mutex};
    shares.clear();
    return std::exchange(waiting, {});
}

}  // namespace vw::nexus
