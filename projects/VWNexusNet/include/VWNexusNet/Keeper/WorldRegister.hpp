#pragma once

#include <VWNexusNet/Group/BanList.hpp>
#include <VWNexusNet/Identity/PublicKey.hpp>

#include <cstddef>
#include <filesystem>
#include <mutex>
#include <set>

namespace vw::nexus {

/// The devices that run the world, by what the world server on this machine said of
/// itself. What the network says about a device is no sign of that. For any thread.
class WorldRegister {
public:
    /// `file` has one key on each line. If it is lost, the servers say again who they
    /// are. Throws std::runtime_error when there is one that cannot be read.
    WorldRegister(std::filesystem::path file, std::size_t most);

    [[nodiscard]] bool has(const PublicKey& device) const;
    [[nodiscard]] std::set<PublicKey> devices() const;
    /// True when every world server has said who it is.
    [[nodiscard]] bool is_full() const;

    /// True when `device` is in it, now or before. False when it is full. Throws
    /// std::runtime_error when the file cannot be written.
    [[nodiscard]] bool enter(const PublicKey& device);

    /// Makes room. Nobody else leaves the register, so that a server cannot be replaced
    /// by another one without the owner of the machine.
    void strike(const BanList& banned);

private:
    void write() const;

    std::filesystem::path file_;
    std::size_t most_;
    mutable std::mutex mutex_;
    std::set<PublicKey> devices_;
};

}  // namespace vw::nexus
