#pragma once

#include <VWNexusNet/Group/WorldDoor.hpp>

#include <filesystem>
#include <mutex>
#include <optional>

namespace vw::client {

/// Reaches the world inside the Nexus network, with an identity that stays in the
/// Keychain of this device.
class NexusDoor {
public:
    using Transport = nexus::NexusTransport;

    struct Settings {
        nexus::NetworkSettings network;
        nexus::DeskSettings desk;
        /// Keeps the encrypted identity, and what is known of the network.
        std::filesystem::path directory;
    };

    explicit NexusDoor(const Settings& settings) : settings_(settings) {}

    /// Takes seconds the first time. Throws std::runtime_error with the reason. For
    /// any thread.
    [[nodiscard]] Transport open();

private:
    Settings settings_;
    std::mutex mutex_;
    std::optional<nexus::WorldDoor> world_;
};

}  // namespace vw::client
