#pragma once

#include <VWNexusNet/Desk/DeskSettings.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>
#include <VWNexusNet/Net/TunnelAddress.hpp>

#include <chrono>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace vw::nexus {

/// A player's way into the group of the world.
class WorldGroup {
public:
    /// A device that looks like a world server. Whether it is one shows only when it
    /// is asked, see NexusTransport::connect().
    struct Candidate {
        bool operator==(const Candidate&) const = default;

        TunnelAddress address;
        PublicKey key;
    };

    using Tell = std::function<void(std::string_view step)>;

    /// All that look like world servers. The first time this asks the desk for a code and joins
    /// with it; after that the network remembers the player. Throws
    /// std::runtime_error with the reason when there is no way in.
    /// `tell` hears each step.
    [[nodiscard]] static std::vector<Candidate> enter(lnsdk::LemonadeNexusClient& client,
                                                      const DeskSettings& desk,
                                                      std::chrono::seconds timeout,
                                                      const Tell& tell = {});

private:
    /// The devices placed in the group, except that of its owner. Honest players are
    /// only members of it.
    [[nodiscard]] static std::vector<Candidate> placed_in(lnsdk::LemonadeNexusClient& client,
                                                          const std::string& group,
                                                          const PublicKey& owner);
};

}  // namespace vw::nexus
