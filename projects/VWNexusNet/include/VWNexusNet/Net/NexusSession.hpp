#pragma once

#include <VWNexusNet/Identity/PublicKey.hpp>
#include <VWNexusNet/Net/NetworkMemory.hpp>
#include <VWNexusNet/Net/NetworkSettings.hpp>
#include <VWNexusNet/Net/NexusClient.hpp>

#include <VWShared/Core/DeviceKey.hpp>

#include <LemonadeNexusSDK/Identity.hpp>

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>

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
        /// Gives the invite that places this device in the group of somebody else.
        /// Nexus decides that the first time a device joins and never again. May
        /// throw std::runtime_error. Without this the device gets its own group.
        std::function<std::string()> invite{};
        /// Joins as Tier 3, which Nexus keeps for servers. Decided like the invite.
        bool is_server = false;
        /// Tells no other device where this one is on the internet. All that they send
        /// each other then goes through a relay.
        bool hides_address = false;
        /// Hears each step of the way in, for a log that shows what took how long.
        std::function<void(std::string_view step)> on_step{};
        /// Whether only devices with a right in the group of this one may reach it.
        bool is_for_members = false;
        /// Re-authenticates before the 24-hour Nexus session token expires.
        std::chrono::milliseconds session_renew_after = std::chrono::hours{12};
    };

    NexusSession(const NetworkSettings& settings, const Device& device);

    /// Joins the network, or joins it again when its servers have let go of this
    /// device. Takes seconds then, and nothing otherwise. Throws std::runtime_error
    /// with the reason; try again later, see Backoff. A server calls it every few
    /// seconds, and so also finds who came while its tunnel opened.
    const NexusClient& join();

    /// Around the time that the system stops the app, as iOS does soon after a player has left
    /// it: it takes the sockets away, and without new ones the tunnel stays silent. For any
    /// thread, and never held up by another call here. go_on() wakes it as well.
    void sleep();
    void wake();

    /// Whether there is a tunnel and its network still knows this device.
    [[nodiscard]] bool is_open() const;
    /// For somebody who was in the world before and is back. The system may have taken the
    /// sockets away meanwhile, so the tunnel gets new ones, unless others play through it.
    /// False when there is no tunnel to go on with, and join() has to open one.
    [[nodiscard]] bool go_on();
    /// Forgets the tunnel and all that the SDK knows, so the next join() is that of an app
    /// that was just started. Not while others play through it.
    void start_again();

    [[nodiscard]] const DeviceKey& device_key() const { return device_.identity.public_key(); }

    /// The key that the network is recognised by from now on. Empty before join().
    [[nodiscard]] const std::string& network_key() const { return memory_.genesis_key; }

    /// The world server that a player was with last, to be tried first.
    [[nodiscard]] std::optional<PublicKey> last_world() const;
    void remember_world(const PublicKey& server);

    void tell(std::string_view step) const;

private:
    [[nodiscard]] std::shared_ptr<const NexusClient> sleeper() const;
    void set_sleeper(std::shared_ptr<const NexusClient> sleeper);
    [[nodiscard]] NexusClient find_network();
    [[nodiscard]] bool is_shared() const;
    void recognise_network();
    void use_invite();
    void remember_servers();
    void remember(NetworkMemory memory);
    void look_for_early_arrivals();
    void renew_session_if_due();

    NetworkSettings settings_;
    Device device_;
    /// Whether this device wrote what it remembers of the network's servers.
    bool is_sealed_ = false;
    NetworkMemory memory_;
    /// Null until a server of the network is known.
    NexusClient client_;
    /// The same for other threads than the one that joins, in a box so that those who hold it
    /// do not count in is_shared(). The lock is never held during a call of the SDK.
    mutable std::mutex sleeper_mutex_;
    std::shared_ptr<const NexusClient> sleeper_;
    bool is_recognised_ = false;
    std::chrono::steady_clock::time_point opened_at_;
    std::chrono::steady_clock::time_point authenticated_at_;
    std::chrono::steady_clock::time_point renew_tried_at_;
    bool has_looked_again_ = false;
};

}  // namespace vw::nexus
