#include <VWNexusNet/Group/WorldDoor.hpp>

#include <algorithm>
#include <random>
#include <stdexcept>
#include <string>

namespace vw::nexus {
namespace {

constexpr std::chrono::seconds kGroupTimeout{15};
constexpr std::chrono::seconds kServerTimeout{6};

}  // namespace

WorldDoor::WorldDoor(const NetworkSettings& network, const DeskSettings& desk,
                     const NexusSession::Device& device)
    : session_(network, device), desk_(desk) {}

NexusTransport WorldDoor::open(const std::optional<lnsdk::Identity>& person) {
    const auto& client = session_.join();
    const NexusTransport::Trust trust{desk_.owner, session_.device_key()};
    std::string problem;
    for (const auto& server : in_order(WorldGroup::enter(*client, desk_, kGroupTimeout))) {
        try {
            auto transport = NexusTransport::connect(client, server.address, kWorldPort, trust,
                                                     kServerTimeout);
            session_.remember_world(server.key);
            if (person) {
                transport.speak_for(*person, session_.device_key());
            }
            return transport;
        } catch (const std::runtime_error& error) {
            problem = error.what();
        }
    }
    throw std::runtime_error(problem);
}

// Nobody gets to the front of the list by the choice of a key, and who was here before
// loses no time.
std::vector<WorldGroup::Candidate> WorldDoor::in_order(
    std::vector<WorldGroup::Candidate> servers) const {
    std::ranges::shuffle(servers, std::random_device{});
    std::ranges::stable_partition(servers, [last = session_.last_world()](const auto& server) {
        return server.key == last;
    });
    return servers;
}

}  // namespace vw::nexus
