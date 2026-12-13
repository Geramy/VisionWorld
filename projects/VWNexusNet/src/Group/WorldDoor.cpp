#include <VWNexusNet/Group/WorldDoor.hpp>

#include <VWShared/Core/Protocol.hpp>

#include <algorithm>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>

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
    std::optional<NexusTransport> other_version;
    const auto servers = WorldGroup::enter(
        *client, desk_, kGroupTimeout, [this](std::string_view step) { session_.tell(step); });
    for (const auto& server : in_order(servers)) {
        try {
            auto transport = NexusTransport::connect(client, server.address, kWorldPort, trust,
                                                     kServerTimeout);
            session_.tell("A world server answered");
            if (transport.protocol() != kProtocolVersion) {
                other_version.emplace(std::move(transport));
                continue;
            }
            session_.remember_world(server.key);
            if (person) {
                transport.speak_for(*person, session_.device_key());
            }
            return transport;
        } catch (const std::runtime_error& error) {
            problem = error.what();
        }
    }
    // It refuses the app, which then knows which of the two is too old.
    if (other_version) {
        return std::move(*other_version);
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
