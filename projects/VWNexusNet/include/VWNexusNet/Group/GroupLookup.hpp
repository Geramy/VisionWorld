#pragma once

#include <VWNexusNet/Identity/PublicKey.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>

#include <optional>
#include <string>

namespace vw::nexus {

/// Finds the group of the world among those that this identity is in.
class GroupLookup {
public:
    /// The id of the group that `owner` made, or nothing when this identity is not
    /// in it. Throws std::runtime_error when the network does not answer.
    [[nodiscard]] static std::optional<std::string> owned_by(lnsdk::LemonadeNexusClient& client,
                                                             const PublicKey& owner);
};

}  // namespace vw::nexus
