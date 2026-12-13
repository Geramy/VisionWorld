#pragma once

#include <VWNexusNet/Identity/PublicKey.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>

#include <cstddef>
#include <filesystem>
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

    /// As owned_by(), but only ever the one that the file `memory` names. It is written
    /// there the first time. Throws std::runtime_error when that group is missing or
    /// another one is in its place.
    [[nodiscard]] static std::string known(lnsdk::LemonadeNexusClient& client,
                                           const PublicKey& owner,
                                           const std::filesystem::path& memory);

    /// How many other groups carry the key of `owner`, without those inside that one.
    [[nodiscard]] static std::size_t others(lnsdk::LemonadeNexusClient& client,
                                            const PublicKey& owner);
};

}  // namespace vw::nexus
