#include <VWNexusNet/Group/GroupOwner.hpp>

#include <VWNexusNet/Group/GroupLookup.hpp>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace vw::nexus {
namespace {

/// An app uses its code at once, but Nexus lets none end sooner than this.
constexpr std::uint32_t kInviteSeconds = 60;

}  // namespace

GroupOwner::GroupOwner(NexusClient client, const PublicKey& identity,
                       const std::filesystem::path& memory,
                       const std::optional<PublicKey>& founder)
    : client_(std::move(client)),
      identity_(identity),
      group_(GroupLookup::known(*client_, founder.value_or(identity), memory)) {}

std::optional<std::string> GroupOwner::invite_player() {
    return invite({"read", "connect_private"});
}

std::optional<std::string> GroupOwner::invite_world() {
    return invite({"read"});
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

std::optional<GroupOwner::Census> GroupOwner::count() {
    const auto devices = client_->get_group_devices(group_);
    const auto entries = client_->get_group_members(group_);
    if (!devices.ok || !entries.ok) {
        return std::nullopt;
    }
    std::set<PublicKey> connecting;
    for (const auto& entry : entries.value) {
        const auto key = PublicKey::parse(entry.management_pubkey);
        if (key && std::ranges::any_of(entry.permissions, [](const auto& permission) {
                return permission.starts_with("connect");
            })) {
            connecting.insert(*key);
        }
    }
    connecting.erase(identity_);
    Census census{{}, connecting.size()};
    for (const auto& device : devices.value) {
        const auto key = PublicKey::parse(device.mgmt_pubkey);
        if (key && device.parent_id == group_ && *key != identity_) {
            const auto is_player = connecting.contains(*key);
            census.placed.push_back({*key, device.node_id, is_player});
        }
    }
    return census;
}

bool GroupOwner::remove(const Placed& device) {
    return client_->delete_node(device.node).ok;
}

GroupOwner::Removal GroupOwner::remove(const BanList& list) {
    Removal removal;
    if (list.is_empty()) {
        return removal;
    }
    const auto note = [&](const PublicKey& key, bool is_done) {
        (is_done ? removal.done : removal.failed).insert(key);
    };
    for (const auto& device : count().value_or(Census{}).placed) {
        if (list.has(device.key)) {
            note(device.key, remove(device));
        }
    }
    for (const auto& member : client_->get_group_members(group_).value) {
        const auto key = PublicKey::parse(member.management_pubkey);
        if (key && *key != identity_ && list.has(*key)) {
            note(*key, client_->remove_group_member(group_, member.management_pubkey).ok);
        }
    }
    if (!removal.done.empty()) {
        client_->refresh_mesh_peers();
    }
    return removal;
}

}  // namespace vw::nexus
