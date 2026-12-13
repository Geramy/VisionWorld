#pragma once

#include <VWNexusNet/Identity/PublicKey.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>

#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace vw::nexus {

/// What one of the owner's machines finds out about its own rights. It asks Nexus and
/// changes nothing.
class MachineView {
public:
    /// `founder` is the first keeper, who made the group of the players. The file
    /// `memory` holds which one that is, see GroupLookup::known.
    MachineView(NexusClient client, const PublicKey& founder, std::filesystem::path memory)
        : client_(std::move(client)), founder_(founder), memory_(std::move(memory)) {}

    /// The groups that this machine is an admin of.
    [[nodiscard]] std::vector<std::string> administered();

    /// What a helper still waits for, in words, and nothing when it may run a part of the
    /// world. Throws std::runtime_error when the network does not answer.
    [[nodiscard]] std::string lacks_as_helper();
    /// The same for the spare keeper. Throws also when the players' group is another one
    /// than before.
    [[nodiscard]] std::string lacks_as_spare();

    /// Makes an empty group in `group` and removes it. False when the network refuses.
    [[nodiscard]] bool tries_right_in(const std::string& group);
    /// For an admin of the players: takes the right to talk to the helpers from a main
    /// world server for a moment. False when the network refuses or there is none.
    [[nodiscard]] bool tries_right_over_machines();

private:
    NexusClient client_;
    PublicKey founder_;
    std::filesystem::path memory_;
};

}  // namespace vw::nexus
