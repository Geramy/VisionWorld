#include <VWNexusNet/Group/WorldGroup.hpp>

#include <VWNexusNet/Desk/DeskClient.hpp>
#include <VWNexusNet/Group/GroupLookup.hpp>

#include <VWClientCore/Net/WorldClosed.hpp>

#include <stdexcept>
#include <thread>

namespace vw::nexus {
namespace {

using Clock = std::chrono::steady_clock;

/// The servers of the network take a moment to tell each other what is new.
constexpr std::chrono::milliseconds kPause{500};
/// So that somebody who waits hears that the network goes on answering.
constexpr int kLooksPerStep = 8;

}  // namespace

std::vector<WorldGroup::Candidate> WorldGroup::enter(lnsdk::LemonadeNexusClient& client,
                                                     const DeskSettings& desk,
                                                     std::chrono::seconds timeout,
                                                     const Tell& tell) {
    const auto say = [&](std::string_view step) {
        if (tell) {
            tell(step);
        }
    };
    const auto deadline = Clock::now() + timeout;
    say("Asking for the group of the world");
    auto group = GroupLookup::owned_by(client, desk.owner);
    if (!group) {
        say("Asking the desk for an invite");
        const auto invite = DeskClient::ask_for_invite(desk, timeout);
        say("The desk gave an invite");
        for (auto accepted = client.accept_invite(invite); !accepted.ok;
             accepted = client.accept_invite(invite)) {
            if (Clock::now() + kPause > deadline) {
                throw std::runtime_error("the network does not take the code: " + accepted.error);
            }
            std::this_thread::sleep_for(kPause);
        }
        say("The network took the invite");
    }
    for (int looks = 1;; ++looks) {
        if (looks % kLooksPerStep == 0) {
            say("Still looking for the servers of the world");
        }
        group = group ? group : GroupLookup::owned_by(client, desk.owner);
        auto servers = group ? placed_in(client, *group, desk.owner)
                             : std::vector<Candidate>{};
        if (!servers.empty()) {
            say("Found the servers of the world");
            client.refresh_mesh_peers();
            return servers;
        }
        if (Clock::now() + kPause > deadline) {
            if (group) {
                throw client::WorldClosed("no server of the world is in its group");
            }
            throw std::runtime_error("the network does not let this device into the world");
        }
        std::this_thread::sleep_for(kPause);
    }
}

std::vector<WorldGroup::Candidate> WorldGroup::placed_in(lnsdk::LemonadeNexusClient& client,
                                                         const std::string& group,
                                                         const PublicKey& owner) {
    const auto devices = client.get_group_devices(group);
    if (!devices.ok) {
        throw std::runtime_error("cannot ask for the servers of the world: " + devices.error);
    }
    std::vector<Candidate> candidates;
    for (const auto& device : devices.value) {
        const auto address = TunnelAddress::parse(device.tunnel_ip);
        const auto key = PublicKey::parse(device.mgmt_pubkey);
        if (address && key && !device.member && *key != owner && device.can_connect) {
            candidates.push_back({*address, *key});
        }
    }
    return candidates;
}

}  // namespace vw::nexus
