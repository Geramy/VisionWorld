#include <VWClient/Net/NexusDoor.hpp>

#include <VWClient/Debug/StartupLog.hpp>
#include <VWNexusNet/Identity/KeychainIdentity.hpp>
#include <VWNexusNet/Identity/PersonKeyring.hpp>
#include <VWNexusNet/Identity/PublicKey.hpp>
#include <VWNexusNet/Identity/SharedKeychain.hpp>

#include <chrono>
#include <stdexcept>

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

}  // namespace

NexusDoor::Transport NexusDoor::open() {
    const std::scoped_lock lock{mutex_};
    if (!world_) {
        std::filesystem::create_directories(settings_.directory);
        const auto identity = nexus::KeychainIdentity::load_or_create(settings_.directory);
        nexus::NexusSession::Device device{identity, "vision-world-player",
                                           settings_.directory / "network.json"};
        device.on_step = StartupLog::write;
        world_.emplace(settings_.network, settings_.desk, device);
        sleeper_ = &*world_;
    }
    return world_->open(person());
}

void NexusDoor::sleep() {
    if (auto* world = sleeper_.load()) {
        world->sleep();
    }
}

void NexusDoor::wake() {
    if (auto* world = sleeper_.load()) {
        world->wake();
    }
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
