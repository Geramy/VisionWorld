#include <VWNexusNet/Group/GroupOwner.hpp>

#include <VWNexusNet/Group/GroupLookup.hpp>

#include <nlohmann/json.hpp>

#include <stdexcept>
#include <utility>

namespace vw::nexus {
namespace {

/// An app uses its code at once, but Nexus lets none end sooner than this.
constexpr std::uint32_t kInviteSeconds = 60;

}  // namespace

GroupOwner::GroupOwner(NexusClient client, const PublicKey& identity)
    : client_(std::move(client)), identity_(identity) {
    auto group = GroupLookup::owned_by(*client_, identity);
    if (!group) {
        throw std::runtime_error("this identity has no group of its own");
    }
    group_ = *std::move(group);
}

std::optional<std::string> GroupOwner::invite_player() {
    return invite({"read", "connect_private"});
}

std::optional<std::string> GroupOwner::invite_world() {
    return invite({"read"});
}

std::optional<std::size_t> GroupOwner::count_worlds() {
    const auto found = worlds();
    return found.ok ? std::optional{found.value.size()} : std::nullopt;
}

std::optional<std::string> GroupOwner::invite(const std::vector<std::string>& permissions) {
    const auto made = client_->create_link_token(kInviteSeconds, group_, permissions);
    if (!made.ok) {
        return std::nullopt;
    }
    const auto token = made.value.find("link_token");
    return token != made.value.end() && token->is_string()
               ? std::optional{token->get<std::string>()}
               : std::nullopt;
}

lnsdk::Result<std::vector<lnsdk::NetworkDevice>> GroupOwner::worlds() {
    auto devices = client_->get_group_devices(group_);
    std::erase_if(devices.value, [this](const auto& device) {
        return device.member || PublicKey::parse(device.mgmt_pubkey) == identity_;
    });
    return devices;
}

std::set<PublicKey> GroupOwner::remove(const BanList& list) {
    std::set<PublicKey> removed;
    if (list.is_empty()) {
        return removed;
    }
    const auto remove_if_banned = [&](const std::string& key, auto&& remove) {
        const auto device = PublicKey::parse(key);
        if (device && *device != identity_ && list.has(*device) && remove().ok) {
            removed.insert(*device);
        }
    };
    for (const auto& world : worlds().value) {
        remove_if_banned(world.mgmt_pubkey, [&] { return client_->delete_node(world.node_id); });
    }
    for (const auto& member : client_->get_group_members(group_).value) {
        const auto& key = member.management_pubkey;
        remove_if_banned(key, [&] { return client_->remove_group_member(group_, key); });
    }
    if (!removed.empty()) {
        client_->refresh_mesh_peers();
    }
    return removed;
}

}  // namespace vw::nexus
