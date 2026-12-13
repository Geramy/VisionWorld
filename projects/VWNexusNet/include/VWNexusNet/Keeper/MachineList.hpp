#pragma once

#include <VWNexusNet/Identity/PublicKey.hpp>

#include <filesystem>
#include <set>

namespace vw::nexus {

/// The machines that the owner named in a file: one whole public key on each line, then
/// whatever helps to remember it. Lines that begin with # say nothing.
class MachineList {
public:
    /// Empty without the file. Throws std::runtime_error when it cannot be read, as
    /// nobody may lose a right because of a broken disk.
    [[nodiscard]] static MachineList read(const std::filesystem::path& file);

    [[nodiscard]] bool has(const PublicKey& machine) const { return keys_.contains(machine); }

private:
    std::set<PublicKey> keys_;
};

}  // namespace vw::nexus
