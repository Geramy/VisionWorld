#pragma once

#include <VWNexusNet/Net/NexusClient.hpp>
#include <VWNexusNet/Net/NexusDatagrams.hpp>
#include <VWNexusNet/Net/TunnelAddress.hpp>

#include <VWShared/Net/LinkTransport.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>

namespace vw::nexus {

/// A LinkTransport inside a WireGuard tunnel. Everything is encrypted, and
/// address_of() names the device that a peer really is.
class NexusTransport : public net::LinkTransport<NexusTransport, NexusDatagrams> {
public:
    /// Waits for players, over TCP and UDP at `port` inside the tunnel. Throws
    /// std::runtime_error when it cannot.
    [[nodiscard]] static NexusTransport listen(const NexusClient& client, std::uint16_t port,
                                               std::size_t max_clients,
                                               const net::LinkTimes& times = {});

    /// Connects to the server at `address`, which is then the peer kServer. A
    /// client may have several of these, to different servers. Throws
    /// std::runtime_error when it does not answer in time.
    [[nodiscard]] static NexusTransport connect(const NexusClient& client, TunnelAddress address,
                                                std::uint16_t port,
                                                std::chrono::milliseconds timeout,
                                                const net::LinkTimes& times = {});

private:
    using net::LinkTransport<NexusTransport, NexusDatagrams>::LinkTransport;
};

}  // namespace vw::nexus
