#pragma once

#include <VWNexusNet/Desk/DeskSettings.hpp>
#include <VWNexusNet/Net/NetworkSettings.hpp>
#include <VWNexusNet/Net/NexusSession.hpp>
#include <VWNexusNet/Net/NexusTransport.hpp>

#include <cstdint>

namespace vw::nexus {

/// A player's whole way from nothing but an app to a world server. Nobody types a
/// code or an address.
class WorldDoor {
public:
    static constexpr std::uint16_t kWorldPort = 7777;

    WorldDoor(const NetworkSettings& network, const DeskSettings& desk,
              const NexusSession::Device& device);

    /// Takes seconds the first time. Throws std::runtime_error with the reason; try
    /// again later, see Backoff. May be called for several visits at once, but from
    /// one thread.
    [[nodiscard]] NexusTransport open();

private:
    NexusSession session_;
    DeskSettings desk_;
};

}  // namespace vw::nexus
