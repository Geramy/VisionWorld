#pragma once

#include <VWNexusNet/Net/NetworkMemory.hpp>
#include <VWNexusNet/Net/NetworkSettings.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>

#include <VWShared/Core/DeviceKey.hpp>

#include <LemonadeNexusSDK/Identity.hpp>

#include <cstdint>
#include <filesystem>
#include <string>

namespace vw::nexus {

/// Keeps this device in the Nexus network.
class NexusSession {
public:
    struct Device {
        lnsdk::Identity identity;
        /// What Nexus calls it and, the first time, its group.
        std::string name;
        /// Where it remembers the network.
        std::filesystem::path memory;
        /// Of the tunnel, outside. 0 takes a free one.
        std::uint16_t udp_port = 0;
    };

    NexusSession(const NetworkSettings& settings, const Device& device);

    /// Joins the network, or joins it again when its servers have let go of this
    /// device. Takes seconds then, and nothing otherwise. Throws std::runtime_error
    /// with the reason; try again later, see Backoff.
    const NexusClient& join();

    [[nodiscard]] const DeviceKey& device_key() const { return device_.identity.public_key(); }

    /// The key that the network is recognised by from now on. Empty before join().
    [[nodiscard]] const std::string& network_key() const { return memory_.genesis_key; }

private:
    [[nodiscard]] NexusClient find_network();
    void recognise_network();
    void remember_servers();
    void remember(NetworkMemory memory);

    NetworkSettings settings_;
    Device device_;
    NetworkMemory memory_;
    /// Null until a server of the network is known.
    NexusClient client_;
    bool is_recognised_ = false;
};

}  // namespace vw::nexus
