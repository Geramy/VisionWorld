#include <VWNexusNet/Group/WorldDoor.hpp>

#include <VWNexusNet/Group/WorldGroup.hpp>

#include <stdexcept>

namespace vw::nexus {
namespace {

constexpr std::chrono::seconds kGroupTimeout{15};
constexpr std::chrono::seconds kServerTimeout{6};

}  // namespace

WorldDoor::WorldDoor(const NetworkSettings& network, const DeskSettings& desk,
                     const NexusSession::Device& device)
    : session_(network, device), desk_(desk) {}

NexusTransport WorldDoor::open() {
    const auto& client = session_.join();
    std::string problem;
    for (const auto& server : WorldGroup::enter(*client, desk_, kGroupTimeout)) {
        try {
            return NexusTransport::connect(client, server, kWorldPort, kServerTimeout);
        } catch (const std::runtime_error& error) {
            problem = error.what();
        }
    }
    throw std::runtime_error(problem);
}

}  // namespace vw::nexus
