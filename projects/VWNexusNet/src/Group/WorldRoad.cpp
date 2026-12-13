#include <VWNexusNet/Group/WorldRoad.hpp>

#include <VWNexusNet/Group/MachineGroup.hpp>
#include <VWNexusNet/Group/WorldDoor.hpp>
#include <VWNexusNet/Net/NexusTransport.hpp>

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

// Players may reach a helper too. Only a main world server can do so without being an admin.
std::vector<WorldRoad::Trip> WorldRoad::go(std::size_t times) {
    const auto own = client_->get_tree_node(client_->node_id());
    require(own);
    const auto devices = client_->fetch_mesh_peers(client_->node_id());
    require(devices);

    std::vector<Trip> trips;
    for (const auto& [key, rights] : MachineGroup::entries_of(*client_, own.value.parent_id)) {
        const auto has = [&](const char* right) {
            return std::ranges::find(rights, right) != rights.end();
        };
        if (has("admin") || !has("connect_private")) {
            continue;
        }
        Trip trip{key, {}, {}};
        for (const auto& device : devices.value) {
            const auto address = TunnelAddress::parse(device.tunnel_ip);
            if (address && PublicKey::parse(device.mgmt_pubkey) == key) {
                trip.answers = ask(*address, times);
                trip.path = path_to(device.node_id);
            }
        }
        trips.push_back(std::move(trip));
    }
    return trips;
}

std::vector<std::chrono::microseconds> WorldRoad::ask(TunnelAddress address,
                                                      std::size_t times) const {
    std::vector<std::chrono::microseconds> answers;
    try {
        while (answers.size() < times) {
            answers.push_back(NexusTransport::connect(client_, address, WorldDoor::kWorldPort,
                                                      {founder_, own_}, kTimeout)
                                  .answer_time());
        }
    } catch (const std::runtime_error&) {
        return {};
    }
    std::ranges::sort(answers);
    return answers;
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
