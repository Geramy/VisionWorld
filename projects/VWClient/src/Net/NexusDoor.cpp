#include <VWClient/Net/NexusDoor.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWNexusNet/Identity/KeychainIdentity.hpp>
#include <VWNexusNet/Identity/PersonKeyring.hpp>
#include <VWNexusNet/Identity/PublicKey.hpp>
#include <VWNexusNet/Identity/SharedKeychain.hpp>

#include <chrono>
#include <filesystem>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string_view>

namespace vw::client {
namespace {

std::mutex mesh_mutex;
std::shared_ptr<NexusDoor::PersonalMesh> mesh;

void set_mesh(std::shared_ptr<NexusDoor::PersonalMesh> next) {
    const std::scoped_lock lock{mesh_mutex};
    mesh.swap(next);
}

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
    : settings_(settings), world_([settings](const auto& steps) { return make_door(settings, steps); },
             StartupLog::write) {}

NexusDoor::Transport NexusDoor::open(const std::stop_token& stop) {
    set_mesh(nullptr);
    auto player = std::make_shared<std::optional<lnsdk::Identity>>();
    auto transport = world_.open(stop, [player](nexus::WorldDoor& door) {
        *player = person();
        return door.open(*player);
    });
    if (*player) {
        // The world device belongs to the keeper. The person owns a separate group.
        nexus::NexusSession::Device account{**player, "vision-world",
                                             settings_.directory / "personal-mesh.json"};
        account.is_for_members = true;
        account.hides_address = true;
        set_mesh(std::shared_ptr<PersonalMesh>{new PersonalMesh{
            {settings_.network, account}, nexus::PublicKey{(*player)->public_key()}}});
    }
    return transport;
}

std::shared_ptr<NexusDoor::PersonalMesh> NexusDoor::personal_mesh() {
    const std::scoped_lock lock{mesh_mutex};
    return mesh;
}

void NexusDoor::sleep() {
    constexpr std::chrono::milliseconds kPatience{500};
    set_mesh(nullptr);
    world_.sleep(kPatience);
}

bool NexusDoor::forget_person() {
    set_mesh(nullptr);
    try {
        nexus::SharedKeychain{}.remove_all();
    } catch (const std::runtime_error& error) {
        StartupLog::write(error.what());
    }
    return false;
}

}  // namespace vw::client
