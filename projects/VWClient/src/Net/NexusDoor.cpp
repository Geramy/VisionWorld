#include <VWClient/Net/NexusDoor.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWNexusNet/Identity/KeychainIdentity.hpp>
#include <VWNexusNet/Identity/PersonKeyring.hpp>
#include <VWNexusNet/Identity/PublicKey.hpp>
#include <VWNexusNet/Identity/SharedKeychain.hpp>

#include <chrono>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string_view>

namespace vw::client {
namespace {

/// Read for every visit, as an older key of theirs can still arrive from iCloud. Without
/// one they can walk around as a guest.
std::optional<lnsdk::Identity> person() {
    try {
        const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch());
        nexus::SharedKeychain keychain;
        auto person = nexus::PersonKeyring{keychain}
                          .load_or_create(static_cast<std::uint64_t>(now.count()))
                          .key_pair();
        StartupLog::write("This is the person " +
                          nexus::PublicKey{person.public_key()}.fingerprint());
        return person;
    } catch (const std::runtime_error& error) {
        StartupLog::write(error.what());
        return std::nullopt;
    }
}

std::shared_ptr<nexus::WorldDoor> make_door(const NexusDoor::Settings& settings,
                                            const std::shared_ptr<DoorSteps>& steps) {
    std::filesystem::create_directories(settings.directory);
    const auto identity = nexus::KeychainIdentity::load_or_create(settings.directory);
    nexus::NexusSession::Device device{identity, "vision-world-player",
                                       settings.directory / "network.json"};
    device.on_step = [steps](std::string_view step) { steps->tell(step); };
    return std::make_shared<nexus::WorldDoor>(settings.network, settings.desk, device);
}

}  // namespace

NexusDoor::NexusDoor(const Settings& settings)
    : world_([settings](const auto& steps) { return make_door(settings, steps); },
             StartupLog::write) {}

NexusDoor::Transport NexusDoor::open(const std::stop_token& stop) {
    return world_.open(stop, [](nexus::WorldDoor& door) { return door.open(person()); });
}

void NexusDoor::sleep() {
    constexpr std::chrono::milliseconds kPatience{500};
    world_.sleep(kPatience);
}

bool NexusDoor::forget_person() {
    try {
        nexus::SharedKeychain{}.remove_all();
    } catch (const std::runtime_error& error) {
        StartupLog::write(error.what());
    }
    return false;
}

}  // namespace vw::client
