#pragma once

#include <VWNexusNet/Identity/PublicKey.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>
#include <VWNexusNet/Net/TunnelAddress.hpp>
#include <VWShared/Core/DeviceKey.hpp>

#include <chrono>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace vw::nexus {

/// The way from a helper to the main world servers, tried from end to end: the world
/// server has to answer a question through the tunnel, with a proof that it is one.
class WorldRoad {
public:
    struct Trip {
        PublicKey server;
        /// "lan", "direct" or "relay", as Nexus calls them.
        std::string path;
        /// There and back, for each answer, the shortest first. Empty when nobody answers.
        std::vector<std::chrono::microseconds> answers;
    };

    /// `founder` is who has to have signed for a world server.
    WorldRoad(NexusClient client, const PublicKey& founder, const DeviceKey& own)
        : client_(std::move(client)), founder_(founder), own_(own) {}

    /// Asks each main world server `times` times. Takes seconds when one does not answer.
    /// Throws std::runtime_error when the network does not say who they are.
    [[nodiscard]] std::vector<Trip> go(std::size_t times);

private:
    [[nodiscard]] std::vector<std::chrono::microseconds> ask(TunnelAddress address,
                                                             std::size_t times) const;
    [[nodiscard]] std::string path_to(const std::string& node) const;

    NexusClient client_;
    PublicKey founder_;
    DeviceKey own_;
};

}  // namespace vw::nexus
