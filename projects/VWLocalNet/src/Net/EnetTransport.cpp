#include <VWLocalNet/Net/EnetTransport.hpp>

#include <enet/enet.h>

#include <algorithm>
#include <iterator>
#include <span>
#include <stdexcept>

namespace vw::net {
namespace {

constexpr std::size_t kChannelCount = 2;

enet_uint8 to_enet(packets::Channel channel) {
    return channel == packets::Channel::Reliable ? 1 : 0;
}

packets::Channel from_enet(enet_uint8 channel) {
    return channel == 1 ? packets::Channel::Reliable : packets::Channel::Unreliable;
}

ENetAddress resolve(const std::string& name, std::uint16_t port) {
    ENetAddress address{};
    address.port = port;
    if (enet_address_set_host(&address, name.c_str()) != 0) {
        throw std::runtime_error("cannot find '" + name + "'");
    }
    return address;
}

ENetHost* make_host(const ENetAddress* address, std::size_t max_peers) {
    auto* host = enet_host_create(address, max_peers, kChannelCount, 0, 0);
    if (host == nullptr) {
        throw std::runtime_error(address == nullptr
                                     ? "cannot open a network socket"
                                     : "cannot listen on port " + std::to_string(address->port));
    }
    host->maximumPacketSize = packets::kMaxReliableFrameBytes;
    return host;
}

}  // namespace

void EnetTransport::HostCloser::operator()(_ENetHost* host) const {
    for (auto& peer : std::span{host->peers, host->peerCount}) {
        enet_peer_disconnect_now(&peer, 0);
    }
    enet_host_destroy(host);
}

EnetTransport EnetTransport::listen(const std::string& address, std::uint16_t port,
                                    std::size_t max_clients) {
    const auto where = resolve(address, port);
    return EnetTransport{Host{make_host(&where, max_clients)}};
}

EnetTransport EnetTransport::connect(const std::string& address, std::uint16_t port,
                                     std::chrono::milliseconds timeout) {
    const auto where = resolve(address, port);
    EnetTransport transport{Host{make_host(nullptr, 1)}};
    auto* peer = enet_host_connect(transport.host_.get(), &where, kChannelCount, 0);

    ENetEvent event{};
    if (peer == nullptr ||
        enet_host_service(transport.host_.get(), &event,
                          static_cast<enet_uint32>(timeout.count())) <= 0 ||
        event.type != ENET_EVENT_TYPE_CONNECT) {
        throw std::runtime_error("no server answers at " + address + ":" + std::to_string(port));
    }
    transport.add_peer(*peer, kServer);
    return transport;
}

void EnetTransport::flush() {
    enet_host_flush(host_.get());
}

std::uint16_t EnetTransport::port() const {
    return host_->address.port;
}

bool EnetTransport::do_send(PeerId to, packets::Channel channel, ByteBuffer frame) {
    const auto found = peers_.find(to);
    if (found == peers_.end()) {
        return false;
    }
    const enet_uint32 flags =
        channel == packets::Channel::Reliable ? ENET_PACKET_FLAG_RELIABLE : 0;
    auto* packet = enet_packet_create(frame.data(), frame.size(), flags);
    if (packet == nullptr) {
        return false;
    }
    if (enet_peer_send(found->second, to_enet(channel), packet) != 0) {
        enet_packet_destroy(packet);
        return false;
    }
    return true;
}

std::optional<EnetTransport::Message> EnetTransport::next_message() {
    ENetEvent event{};
    while (enet_host_service(host_.get(), &event, 0) > 0) {
        switch (event.type) {
            case ENET_EVENT_TYPE_CONNECT:
                add_peer(*event.peer, PeerId{next_client_++});
                break;
            case ENET_EVENT_TYPE_DISCONNECT:
                peers_.erase(id_of(*event.peer));
                departed_.push_back(id_of(*event.peer));
                break;
            case ENET_EVENT_TYPE_RECEIVE: {
                Message message{id_of(*event.peer), from_enet(event.channelID), {}};
                const auto bytes = std::as_bytes(std::span{event.packet->data,
                                                           event.packet->dataLength});
                message.frame.assign(bytes.begin(), bytes.end());
                enet_packet_destroy(event.packet);
                return message;
            }
            case ENET_EVENT_TYPE_NONE:
                break;
        }
    }
    return std::nullopt;
}

void EnetTransport::add_peer(_ENetPeer& peer, PeerId id) {
    static_assert(sizeof(peer.data) == sizeof(id));
    peer.data = reinterpret_cast<void*>(static_cast<std::uintptr_t>(id));
    // ENet drops unreliable packets for seconds after a short delay spike. The
    // server already sends at a fixed, small rate, so players would only see a
    // world that stutters. Zero deceleration turns that off.
    enet_peer_throttle_configure(&peer, ENET_PEER_PACKET_THROTTLE_INTERVAL,
                                 ENET_PEER_PACKET_THROTTLE_ACCELERATION, 0);
    peers_.insert_or_assign(id, &peer);
}

PeerId EnetTransport::id_of(const _ENetPeer& peer) {
    return PeerId{reinterpret_cast<std::uintptr_t>(peer.data)};
}

}  // namespace vw::net
