#include <VWClient/Net/NexusDoor.hpp>

#include <VWNexusNet/Identity/KeychainIdentity.hpp>

namespace vw::client {

NexusDoor::Transport NexusDoor::open() {
    const std::scoped_lock lock{mutex_};
    if (!world_) {
        std::filesystem::create_directories(settings_.directory);
        const auto identity = nexus::KeychainIdentity::load_or_create(settings_.directory);
        world_.emplace(settings_.network, settings_.desk,
                       nexus::NexusSession::Device{identity, "vision-world-player",
                                                   settings_.directory / "network.json"});
    }
    return world_->open();
}

}  // namespace vw::client
