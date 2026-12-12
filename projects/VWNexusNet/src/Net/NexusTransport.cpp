#include <VWNexusNet/Net/NexusTransport.hpp>

#include <VWNexusNet/Identity/PersonSignature.hpp>
#include <VWShared/Net/LinkHandshake.hpp>
#include <VWShared/Net/TcpListener.hpp>

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

namespace vw::nexus {
namespace {

constexpr std::uint32_t kLoopback = 0x7F000001;

}  // namespace

// The SDK carries TCP between the tunnel and a socket that only this machine can
// reach. Someone else on this machine who connects to it gets no further: without
// datagrams through the tunnel nobody is let in.

NexusTransport NexusTransport::listen(const NexusClient& client, std::uint16_t port,
                                      std::size_t max_clients, const net::LinkTimes& times) {
    net::TcpListener listener{net::SocketAddress::from_ipv4(kLoopback, 0)};
    auto datagrams = NexusDatagrams::that_know_devices(client, port);
    const auto exposed =
        client->expose_service(port, "tcp:127.0.0.1:" + std::to_string(listener.port()));
    if (!exposed.ok) {
        throw std::runtime_error("cannot listen inside the tunnel: " + exposed.error);
    }
    return {std::move(datagrams), std::move(listener), max_clients, times};
}

NexusTransport NexusTransport::connect(const NexusClient& client, TunnelAddress address,
                                       std::uint16_t port, std::chrono::milliseconds timeout,
                                       const net::LinkTimes& times) {
    using Clock = std::chrono::steady_clock;
    constexpr std::chrono::milliseconds kLongestTry{2'000};

    const auto deadline = Clock::now() + timeout;
    const auto name = address.text() + " in the tunnel";
    const auto entrance = client->open_egress(address.text(), port);
    if (entrance == 0) {
        throw std::runtime_error("the tunnel is closed");
    }
    while (Clock::now() < deadline) {
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline -
                                                                                Clock::now());
        auto link = net::LinkHandshake::with(net::SocketAddress::from_ipv4(kLoopback, entrance),
                                             std::min(left, kLongestTry));
        if (link) {
            NexusTransport transport{NexusDatagrams::at_free_port(client), std::move(*link),
                                     net::SocketAddress::from_ipv4(address.number(), port), times};
            transport.await_server(name, deadline);
            return transport;
        }
    }
    throw std::runtime_error("no server answers at " + name);
}

std::optional<PersonProof> NexusTransport::do_own_proof() {
    const auto ticket = ticket_of(kServer);
    if (!wearer_ || !ticket) {
        return std::nullopt;
    }
    const auto& [person, device] = *wearer_;
    return PersonSignature::make(person, *ticket, device);
}

bool NexusTransport::do_vouches_for(PeerId peer, const PersonProof& proof) {
    const auto ticket = ticket_of(peer);
    const auto device = device_of(peer);
    return ticket && device && PersonSignature::is_good(proof, *ticket, *device);
}

}  // namespace vw::nexus
