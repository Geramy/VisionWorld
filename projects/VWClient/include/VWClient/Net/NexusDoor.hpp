#pragma once

#include <VWClientCore/Net/DoorGuard.hpp>
#include <VWNexusNet/Group/WorldDoor.hpp>

#include <filesystem>
#include <stop_token>

namespace vw::client {

/// Reaches the world inside the Nexus network, with an identity that stays in the
/// Keychain of this device. A way in that gets stuck is dropped, see DoorGuard.
class NexusDoor {
public:
    using Transport = nexus::NexusTransport;

    struct Settings {
        nexus::NetworkSettings network;
        nexus::DeskSettings desk;
        /// Keeps the encrypted identity, and what is known of the network.
        std::filesystem::path directory;
    };

    struct PersonalMesh {
        nexus::NexusSession session;
        nexus::PublicKey owner;
    };

    static std::shared_ptr<PersonalMesh> personal_mesh();

    explicit NexusDoor(const Settings& settings);

    /// Takes seconds the first time. Throws std::runtime_error with the reason, also when
    /// `stop` wants no more.
    [[nodiscard]] Transport open(const std::stop_token& stop);

    /// See nexus::NexusSession. Nothing happens before the first open(). For any thread,
    /// which it holds up for a moment at most.
    void sleep();

    /// The next visit is by someone new, on all devices of the player. False while the
    /// Nexus network still knows this device.
    static bool forget_person();

private:
    Settings settings_;
    DoorGuard<nexus::WorldDoor> world_;
};

}  // namespace vw::client
