#include <VWNexusNet/Net/DeviceDirectory.hpp>

#include <VWNexusNet/Identity/PublicKey.hpp>

#include <algorithm>
#include <utility>

namespace vw::nexus {
namespace {

/// Those who come within this time share one question.
constexpr std::chrono::milliseconds kBetweenQuestions{200};
/// The tunnel hears from Nexus every few seconds.
constexpr std::chrono::seconds kBetweenLooks{1};

}  // namespace

DeviceDirectory::DeviceDirectory(NexusClient client)
    : client_(std::move(client)),
      thread_([this](const std::stop_token& stop) { run(stop); }) {}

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

std::optional<lnsdk::MeshPeer> DeviceDirectory::member_at(TunnelAddress address) {
    const std::scoped_lock lock{mutex_};
    if (Clock::now() - looked_at_ > kBetweenLooks) {
        wants_members_ = true;
        is_wanted_.notify_one();
    }
    const auto member = members_.find(address);
    return member == members_.end() ? std::nullopt : std::optional{*member->second};
}

DeviceDirectory::Members DeviceDirectory::by_address(
    const std::vector<lnsdk::MeshPeer>& members) {
    Members all;
    std::set<TunnelAddress> disputed;
    for (const auto& member : members) {
        const auto address = TunnelAddress::parse(member.tunnel_ip);
        const auto is_member = address && PublicKey::parse(member.mgmt_pubkey) &&
                               !member.permissions.empty();
        if (is_member && !all.emplace(*address, &member).second) {
            disputed.insert(*address);
        }
    }
    for (const auto& address : disputed) {
        all.erase(address);
    }
    return all;
}

std::map<TunnelAddress, DeviceKey> DeviceDirectory::list(
    const std::vector<lnsdk::MeshPeer>& members) {
    std::map<TunnelAddress, DeviceKey> devices;
    for (const auto& [address, member] : by_address(members)) {
        devices.emplace(address, PublicKey::parse(member->mgmt_pubkey)->bytes());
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
    auto members = client_->fetch_mesh_peers(client_->node_id());
    if (!members.ok && members.http_status == 401 && client_->authenticate_ed25519().ok) {
        client_->refresh_mesh_peers();
        members = client_->fetch_mesh_peers(client_->node_id());
    }
    if (members.ok) {
        return list(members.value);
    }
    return known;
}

void DeviceDirectory::run(const std::stop_token& stop) {
    std::unique_lock lock{mutex_};
    while (is_wanted_.wait(lock, stop, [this] { return !wanted_.empty() || wants_members_; })) {
        if (std::exchange(wants_members_, false)) {
            look_at_tunnel(lock);
        }
        if (!wanted_.empty()) {
            look_for_wanted(lock);
            is_wanted_.wait_for(lock, stop, kBetweenQuestions, [] { return false; });
        }
    }
}

void DeviceDirectory::look_for_wanted(std::unique_lock<std::mutex>& lock) {
    const auto wanted = std::exchange(wanted_, {});
    const auto asked_at = Clock::now();
    lock.unlock();
    auto devices = find(wanted);
    lock.lock();
    if (devices) {
        devices_ = *std::move(devices);
        asked_at_ = asked_at;
    }
}

void DeviceDirectory::look_at_tunnel(std::unique_lock<std::mutex>& lock) {
    const auto before = listed_;
    lock.unlock();
    const auto listed = client_->listed_mesh_peers();
    auto members = listed == before ? Members{} : by_address(*listed);
    lock.lock();
    looked_at_ = Clock::now();
    if (listed != before) {
        members_ = std::move(members);
        listed_ = listed;
    }
}

}  // namespace vw::nexus
