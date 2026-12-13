#include <VWNexusNet/Net/DeviceDirectory.hpp>

#include <VWNexusNet/Identity/PublicKey.hpp>

#include <algorithm>
#include <utility>

namespace vw::nexus {
namespace {

/// Those who come within this time share one question.
constexpr std::chrono::milliseconds kBetweenQuestions{200};

}  // namespace

DeviceDirectory::DeviceDirectory(NexusClient client)
    : client_(std::move(client)),
      thread_([this](const std::stop_token& stop) { look(stop); }) {}

std::optional<DeviceKey> DeviceDirectory::at(TunnelAddress address, Clock::time_point since) {
    const std::scoped_lock lock{mutex_};
    if (asked_at_ > since) {
        if (const auto device = devices_.find(address); device != devices_.end()) {
            return device->second;
        }
    }
    wanted_.insert(address);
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

// The tunnel itself keeps a list of those it takes packets from. Who is connected is in it,
// so Nexus, which sends all members each time, is asked only when somebody is missing.
std::optional<std::map<TunnelAddress, DeviceKey>> DeviceDirectory::find(
    const std::set<TunnelAddress>& wanted) const {
    auto known = list(client_->get_mesh_peers());
    if (std::ranges::all_of(wanted, [&](const auto& one) { return known.contains(one); })) {
        return known;
    }
    const auto members = client_->fetch_mesh_peers(client_->node_id());
    return members.ok ? std::optional{list(members.value)} : std::nullopt;
}

void DeviceDirectory::look(const std::stop_token& stop) {
    std::unique_lock lock{mutex_};
    while (is_wanted_.wait(lock, stop, [this] { return !wanted_.empty(); })) {
        const auto wanted = std::exchange(wanted_, {});
        const auto asked_at = Clock::now();
        lock.unlock();
        auto devices = find(wanted);
        lock.lock();
        if (devices) {
            devices_ = *std::move(devices);
            asked_at_ = asked_at;
        }
        is_wanted_.wait_for(lock, stop, kBetweenQuestions, [] { return false; });
    }
}

}  // namespace vw::nexus
