#include <VWNexusNet/Net/DeviceDirectory.hpp>

#include <VWNexusNet/Identity/PublicKey.hpp>

#include <set>

namespace vw::nexus {
namespace {

/// Those who come within this time share one question.
constexpr std::chrono::milliseconds kBetweenQuestions{200};

}  // namespace

DeviceDirectory::DeviceDirectory(NexusClient client)
    : client_(std::move(client)),
      thread_([this](const std::stop_token& stop) { ask_nexus(stop); }) {}

std::optional<DeviceKey> DeviceDirectory::at(TunnelAddress address, Clock::time_point since) {
    const std::scoped_lock lock{mutex_};
    if (asked_at_ > since) {
        if (const auto device = devices_.find(address); device != devices_.end()) {
            return device->second;
        }
    }
    wants_answer_ = true;
    is_wanted_.notify_one();
    return std::nullopt;
}

std::map<TunnelAddress, DeviceKey> DeviceDirectory::list(
    const std::vector<lnsdk::MeshPeer>& members) {
    std::map<TunnelAddress, DeviceKey> devices;
    std::set<TunnelAddress> disputed;
    for (const auto& member : members) {
        const auto address = TunnelAddress::parse(member.tunnel_ip);
        const auto key = PublicKey::parse(member.mgmt_pubkey);
        const auto is_member = address && key && !member.permissions.empty();
        if (is_member && !devices.emplace(*address, key->bytes()).second) {
            disputed.insert(*address);
        }
    }
    for (const auto& address : disputed) {
        devices.erase(address);
    }
    return devices;
}

void DeviceDirectory::ask_nexus(const std::stop_token& stop) {
    std::unique_lock lock{mutex_};
    while (is_wanted_.wait(lock, stop, [this] { return wants_answer_; })) {
        wants_answer_ = false;
        const auto asked_at = Clock::now();
        lock.unlock();
        const auto members = client_->fetch_mesh_peers(client_->node_id());
        auto devices = list(members.value);
        lock.lock();
        if (members.ok) {
            devices_ = std::move(devices);
            asked_at_ = asked_at;
        }
        is_wanted_.wait_for(lock, stop, kBetweenQuestions, [] { return false; });
    }
}

}  // namespace vw::nexus
