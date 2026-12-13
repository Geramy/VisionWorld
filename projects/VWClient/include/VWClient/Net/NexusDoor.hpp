#pragma once

#include <VWNexusNet/Group/WorldDoor.hpp>

#include <atomic>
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

    /// See nexus::NexusSession. Nothing happens before the first open().
    void sleep();
    void wake();

    /// The next visit is by someone new, on all devices of the player. False while the
    /// Nexus network still knows this device.
    static bool forget_person();

private:
    Settings settings_;
    std::mutex mutex_;
    std::optional<nexus::WorldDoor> world_;
    /// For those who cannot wait until open() gives the lock back.
    std::atomic<nexus::WorldDoor*> sleeper_ = nullptr;
};

}  // namespace vw::client
