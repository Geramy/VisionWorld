#pragma once

#include <VWNexusNet/Net/NexusClient.hpp>
#include <VWNexusNet/Net/TunnelAddress.hpp>

#include <VWShared/Core/DeviceKey.hpp>

#include <chrono>
#include <condition_variable>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <stop_token>
#include <thread>
#include <vector>

namespace vw::nexus {

/// Knows which device has which address in the tunnel. The tunnel takes a packet only
/// from the device that Nexus gave its address to, so nobody can pass for another.
class DeviceDirectory {
public:
    using Clock = std::chrono::steady_clock;

    explicit DeviceDirectory(NexusClient client);

    /// Nothing until somebody has looked after `since`: an older answer could name
    /// someone who had the address before. Never waits, so call again.
    [[nodiscard]] std::optional<DeviceKey> at(TunnelAddress address, Clock::time_point since);

    /// Leaves out an address that two devices claim, and who has no right in the group.
    [[nodiscard]] static std::map<TunnelAddress, DeviceKey> list(
        const std::vector<lnsdk::MeshPeer>& members);

private:
    void look(const std::stop_token& stop);
    [[nodiscard]] std::optional<std::map<TunnelAddress, DeviceKey>> find(
        const std::set<TunnelAddress>& wanted) const;

    NexusClient client_;
    std::mutex mutex_;
    std::condition_variable_any is_wanted_;
    std::set<TunnelAddress> wanted_;
    std::map<TunnelAddress, DeviceKey> devices_;
    Clock::time_point asked_at_{};
    std::jthread thread_;
};

}  // namespace vw::nexus
