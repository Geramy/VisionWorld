#include <VWNexusNet/Group/WorldGroup.hpp>

#include <VWNexusNet/Desk/DeskClient.hpp>
#include <VWNexusNet/Group/GroupLookup.hpp>

#include <stdexcept>
#include <thread>

namespace vw::nexus {
namespace {

using Clock = std::chrono::steady_clock;

/// The servers of the network take a moment to tell each other what is new.
constexpr std::chrono::milliseconds kPause{500};

}  // namespace

std::vector<TunnelAddress> WorldGroup::enter(lnsdk::LemonadeNexusClient& client,
                                             const DeskSettings& desk,
                                             std::chrono::seconds timeout) {
    const auto deadline = Clock::now() + timeout;
    auto group = GroupLookup::owned_by(client, desk.owner);
    if (!group) {
        const auto invite = DeskClient::ask_for_invite(desk, timeout);
        for (auto accepted = client.accept_invite(invite); !accepted.ok;
             accepted = client.accept_invite(invite)) {
            if (Clock::now() + kPause > deadline) {
                throw std::runtime_error("the network does not take the code: " + accepted.error);
            }
            std::this_thread::sleep_for(kPause);
        }
    }
    while (true) {
        group = group ? group : GroupLookup::owned_by(client, desk.owner);
        auto servers = group ? servers_of(client, *group, desk.owner)
                             : std::vector<TunnelAddress>{};
        if (!servers.empty()) {
            client.refresh_mesh_peers();
            return servers;
        }
        if (Clock::now() + kPause > deadline) {
            throw std::runtime_error(group ? "no server of the world is in its group"
                                           : "the network does not let this device into the world");
        }
        std::this_thread::sleep_for(kPause);
    }
}

std::vector<TunnelAddress> WorldGroup::servers_of(lnsdk::LemonadeNexusClient& client,
                                                  const std::string& group,
                                                  const PublicKey& owner) {
    const auto devices = client.get_group_devices(group);
    if (!devices.ok) {
        throw std::runtime_error("cannot ask for the servers of the world: " + devices.error);
    }
    std::vector<TunnelAddress> servers;
    for (const auto& device : devices.value) {
        const auto address = TunnelAddress::parse(device.tunnel_ip);
        const auto is_owner = PublicKey::parse(device.mgmt_pubkey) == owner;
        if (address && !device.member && !is_owner && device.can_connect) {
            servers.push_back(*address);
        }
    }
    return servers;
}

}  // namespace vw::nexus
