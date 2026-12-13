#include <VWNexusNet/Group/WorldRoad.hpp>

#include <VWNexusNet/Group/MachineGroup.hpp>
#include <VWNexusNet/Group/WorldDoor.hpp>
#include <VWNexusNet/Net/NexusTransport.hpp>
#include <VWNexusNet/Net/TunnelAddress.hpp>

#include <algorithm>
#include <stdexcept>

namespace vw::nexus {
namespace {

constexpr std::chrono::seconds kTimeout{6};

template <typename Result>
void require(const Result& result) {
    if (!result.ok) {
        throw std::runtime_error("cannot ask who the world servers are: " + result.error);
    }
}

}  // namespace

// Players may reach a helper too. Only a main world server has exactly these rights.
std::vector<WorldRoad::Trip> WorldRoad::go(std::size_t times) {
    const auto own = client_->get_tree_node(client_->node_id());
    require(own);
    const auto entries = MachineGroup::entries_of(*client_, own.value.parent_id);
    const auto devices = client_->fetch_mesh_peers(client_->node_id());
    require(devices);

    std::vector<Trip> trips;
    for (const auto& device : devices.value) {
        const auto key = PublicKey::parse(device.mgmt_pubkey);
        const auto address = TunnelAddress::parse(device.tunnel_ip);
        if (!key || !address || std::ranges::none_of(entries, [&](const auto& entry) {
                return entry.key == *key && entry.permissions == MachineGroup::kColleague;
            })) {
            continue;
        }
        Trip trip{*key, {}, {}};
        try {
            while (trip.answers.size() < times) {
                const auto transport = NexusTransport::connect(
                    client_, *address, WorldDoor::kWorldPort, {founder_, own_}, kTimeout);
                trip.answers.push_back(transport.answer_time());
            }
        } catch (const std::runtime_error&) {
            trip.answers.clear();
        }
        std::ranges::sort(trip.answers);
        trip.path = path_to(device.node_id);
        trips.push_back(std::move(trip));
    }
    return trips;
}

std::string WorldRoad::path_to(const std::string& node) const {
    for (const auto& peer : client_->get_mesh_peers()) {
        if (peer.node_id == node) {
            return peer.path;
        }
    }
    return {};
}

}  // namespace vw::nexus
