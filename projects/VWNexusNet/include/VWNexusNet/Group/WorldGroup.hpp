#pragma once

#include <VWNexusNet/Desk/DeskSettings.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>
#include <VWNexusNet/Net/TunnelAddress.hpp>

#include <chrono>
#include <string>
#include <vector>

namespace vw::nexus {

/// A player's way into the group of the world.
class WorldGroup {
public:
    /// The world servers. The first time this asks the desk for a code and joins
    /// with it; after that the network remembers the player. Throws
    /// std::runtime_error with the reason when there is no way in.
    [[nodiscard]] static std::vector<TunnelAddress> enter(lnsdk::LemonadeNexusClient& client,
                                                          const DeskSettings& desk,
                                                          std::chrono::seconds timeout);

private:
    /// The devices placed in the group, except that of its owner. Players are only
    /// members of it.
    [[nodiscard]] static std::vector<TunnelAddress> servers_of(lnsdk::LemonadeNexusClient& client,
                                                               const std::string& group,
                                                               const PublicKey& owner);
};

}  // namespace vw::nexus
